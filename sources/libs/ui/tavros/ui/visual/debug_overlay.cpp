#include <tavros/ui/visual/debug_overlay.hpp>

#include <tavros/ui/ui_context.hpp>

#include <algorithm>
#include <charconv>
#include <system_error>

namespace tavros::ui
{

    namespace
    {
        /// Number of symbols (UTF-8 code points), not bytes.
        size_t utf8_length(core::string_view s) noexcept
        {
            size_t n = 0;
            for (char c : s) {
                if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) {
                    ++n;
                }
            }
            return n;
        }

        /// Byte offset of the symbol number `count`, so s.substr(0, offset) has `count` symbols.
        size_t utf8_offset(core::string_view s, size_t count) noexcept
        {
            size_t n = 0;
            for (size_t i = 0; i < s.size(); ++i) {
                if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
                    if (n == count) {
                        return i;
                    }
                    ++n;
                }
            }
            return s.size();
        }

        /// Sign, optional prefix (0b 0o 0d 0x) and digits of the magnitude. Unknown base is decimal.
        core::string_view format_integer(char (&buf)[72], uint64 magnitude, bool negative, int base, bool prefix) noexcept
        {
            if (base != 2 && base != 8 && base != 10 && base != 16) {
                base = 10;
            }

            char* p = buf;
            if (negative) {
                *p++ = '-';
            }
            if (prefix) {
                *p++ = '0';
                *p++ = base == 2 ? 'b' : base == 8 ? 'o'
                                   : base == 16    ? 'x'
                                                   : 'd';
            }
            const auto res = std::to_chars(p, buf + sizeof(buf), magnitude, base);
            return core::string_view(buf, static_cast<size_t>(res.ptr - buf));
        }
    } // namespace

    debug_overlay::debug_overlay(ui_context* ctx) noexcept
        : m_ctx(ctx)
        , m_font(nullptr)
        , m_font_size(static_cast<float>(k_default_font_size_pt))
        , m_font_color(math::colors::k_black)
        , m_max_width(k_default_max_width)
        , m_precision(k_default_precision)
    {
        TAV_ASSERT(m_ctx);
    }

    void debug_overlay::set_position(math::vec2 pos) noexcept
    {
        m_position = pos;
    }

    void debug_overlay::set_max_width(float w) noexcept
    {
        m_max_width = w;
    }

    debug_overlay& debug_overlay::font_family(core::string_view family) noexcept
    {
        m_font = m_ctx->load_font(family);
        return *this;
    }

    debug_overlay& debug_overlay::font_size(float size) noexcept
    {
        m_font_size = size;
        return *this;
    }

    debug_overlay& debug_overlay::font_color(math::color32 color) noexcept
    {
        m_font_color = color;
        return *this;
    }

    debug_overlay& debug_overlay::real_precision(int32 p) noexcept
    {
        m_precision = std::clamp(p, 0, k_max_precision);
        return *this;
    }

    void debug_overlay::append_raw(core::string_view str, float size, math::color32 color)
    {
        if (str.empty()) {
            return;
        }
        const auto* font = m_font ? m_font : m_ctx->default_font();
        m_text.append_text(str, {font, m_ctx->pt_to_dp(size), color});
    }

    debug_overlay& debug_overlay::emit(core::string_view text, const write_style& st)
    {
        const float size = st.size > 0.0f ? st.size : m_font_size;
        const auto  color = st.color.is_transparent() ? m_font_color : st.color;

        size_t left = 0;
        size_t right = 0;

        if (st.max_width > 0) {
            const auto limit = static_cast<size_t>(st.max_width);
            const auto len = utf8_length(text);
            if (len > limit) {
                text = text.substr(0, utf8_offset(text, limit));
            } else {
                const size_t pad = limit - len;
                if (st.align < 0) {
                    right = pad;
                } else if (st.align == 0) {
                    left = pad / 2;
                    right = pad - left;
                } else {
                    left = pad;
                }
            }
        }

        left += st.leading_spaces;
        constexpr char k_spaces[] = "                                "; // 32
        const auto     spaces = [&](size_t count) {
            while (count > 0) {
                const size_t n = std::min(count, sizeof(k_spaces) - 1);
                append_raw(core::string_view(k_spaces, n), size, color);
                count -= n;
            }
        };

        spaces(left);
        append_raw(text, size, color);
        spaces(right);
        return *this;
    }

    debug_overlay& debug_overlay::write_str(core::string_view str, write_style st)
    {
        return emit(str, st);
    }

    debug_overlay& debug_overlay::write_int(int64 v, write_style st)
    {
        const bool negative = v < 0;
        // 0 - uint64(v) is correct for INT64_MIN too
        const uint64 magnitude = negative ? (0ull - static_cast<uint64>(v)) : static_cast<uint64>(v);

        char buf[72];
        return emit(format_integer(buf, magnitude, negative, st.base, st.flags.has_flag(write_flags::int_prefix)), st);
    }

    debug_overlay& debug_overlay::write_uint(uint64 v, write_style st)
    {
        char buf[72];
        return emit(format_integer(buf, v, false, st.base, st.flags.has_flag(write_flags::int_prefix)), st);
    }

    debug_overlay& debug_overlay::write_real(double v, write_style st)
    {
        const int precision = st.precision >= 0
                                ? std::min<int>(st.precision, k_max_precision)
                                : m_precision;

        char buf[352];

        auto res = std::to_chars(
            buf, buf + sizeof(buf),
            v, std::chars_format::fixed, precision
        );

        if (res.ec != std::errc{}) {
            res = std::to_chars(
                buf, buf + sizeof(buf),
                v, std::chars_format::scientific, precision
            );
        }

        if (res.ec != std::errc{}) {
            return emit("?", st);
        }

        return emit(core::string_view(buf, static_cast<size_t>(res.ptr - buf)), st);
    }

    debug_overlay& debug_overlay::write_bool(bool v, write_style st)
    {
        if (st.flags.has_flag(write_flags::alt_bool)) {
            return emit(v ? "yes" : "no", st);
        }
        return emit(v ? "true" : "false", st);
    }

    debug_overlay& debug_overlay::write_bool_styled(bool v, write_style true_style, write_style false_style)
    {
        return v ? write_bool(v, true_style) : write_bool(v, false_style);
    }

    debug_overlay& debug_overlay::write_vec2(math::vec2 v, write_style st)
    {
        return write(v.x, st).write_str(", ").write(v.y, st);
    }

    debug_overlay& debug_overlay::val_pos(math::vec2 v)
    {
        return write_str("X").write(v.width, k_val_dec_num_style).write_str(", Y").write(v.height, k_val_dec_num_style);
    }

    debug_overlay& debug_overlay::val_size(math::vec2 v)
    {
        return write_str("W").write(v.width, k_val_dec_num_style).write_str(", H").write(v.height, k_val_dec_num_style);
    }

    debug_overlay& debug_overlay::val_str(core::string_view v)
    {
        return write_str("\"").write_str(v, k_val_str_style).write_str("\"");
    }

    debug_overlay& debug_overlay::val_flag(core::string_view v)
    {
        return write_str(v, k_val_flag_style);
    }

    debug_overlay& debug_overlay::val_enum(core::string_view v)
    {
        return write_str(v, k_val_enum_style);
    }

    debug_overlay& debug_overlay::write_vec3(math::vec3 v, write_style st)
    {
        return write(v.x, st).write_str(", ").write(v.y, st).write_str(", ").write(v.z, st);
    }

    debug_overlay& debug_overlay::write_vec4(math::vec4 v, write_style st)
    {
        return write(v.x, st).write_str(", ").write(v.y, st).write_str(", ").write(v.z, st).write_str(", ").write(v.w, st);
    }

    debug_overlay& debug_overlay::write_thickness4(thickness4 v, write_style st)
    {
        return write_str("L").write(v.left, st).write_str(", T").write(v.top, st).write_str(", R").write(v.right, st).write_str(", B").write(v.bottom, st);
    }

    debug_overlay& debug_overlay::write_radius4(radius4 v, write_style st)
    {
        return write_str("TL").write(v.top_left, st).write_str(", TR").write(v.top_right, st).write_str(", BR").write(v.bottom_right, st).write_str(", BL").write(v.bottom_left, st);
    }

    debug_overlay& debug_overlay::write_aabb2(aabb2 v, write_style st)
    {
        return write_str("L").write(v.left, st).write_str(", T").write(v.top, st).write_str(", R").write(v.right, st).write_str(", B").write(v.bottom, st);
    }

    debug_overlay& debug_overlay::ln(uint8 count)
    {
        for (uint8 i = 0; i < count; ++i) {
            append_raw("\n", m_font_size, m_font_color);
        }
        return *this;
    }

    void debug_overlay::draw_and_reset()
    {
        if (m_text.empty()) {
            return;
        }

        m_text.set_line_wrap_width(m_max_width);

        constexpr float k_pad = 16.0f;
        constexpr float k_border = 3.0f;
        constexpr float k_border_radius = 8.0f;

        const auto screen_bounds = m_ctx->ui_bounds();
        const auto overlay_pos = m_position + math::vec2(k_pad);
        const auto text_bounds = m_text.layout();

        const auto size = math::vec2(text_bounds.width(), text_bounds.height());
        const auto outer_size = size + math::vec2(k_pad * 2.0f);

        const auto max_origin = math::max(screen_bounds.max - outer_size - screen_bounds.min, math::vec2(0.0f));
        const auto origin = screen_bounds.min + math::clamp(overlay_pos - screen_bounds.min, math::vec2(0.0f), max_origin);

        const auto bounds = geometry::aabb2(origin.x, origin.y, origin.x + size.x, origin.y + size.y);
        const auto panel_bounds = bounds.expanded(k_pad);

        auto& r = m_ctx->ui_renderer();

        // Shadow
        r.rect(panel_bounds, radius4(k_border_radius))
            .fill_color(0x60C0C0C0)
            .cut_rect(panel_bounds, radius4(k_border_radius))
            .edge(0.0f, 2.0f)
            .draw();

        // Background
        r.rect(panel_bounds, radius4(k_border_radius))
            .fill_color(math::colors::k_white)
            .draw();

        // Border
        r.rect(panel_bounds, radius4(k_border_radius))
            .fill_color(math::colors::k_black)
            .cut_rect(panel_bounds.shrinked(k_border), radius4(k_border_radius - k_border))
            .draw();

        // Text
        m_ctx->painter().draw_text(*m_ctx, m_text.glyphs(), m_text.lines(), origin, bounds, visual_state_flags::debug_no_shadow);

        m_text.clear();
    }

} // namespace tavros::ui
