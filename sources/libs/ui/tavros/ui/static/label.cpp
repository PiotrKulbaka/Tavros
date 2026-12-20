#include <tavros/ui/static/label.hpp>

#include <algorithm>

namespace tavros::ui
{

    namespace
    {
        float align_factor(text_align align) noexcept
        {
            switch (align) {
            case text_align::left:
                return 0.0f;
            case text_align::center:
                return 0.5f;
            case text_align::right:
                return 1.0f;
            }
            TAV_UNREACHABLE();
        }

        core::string_view to_string(text_align align) noexcept
        {
            switch (align) {
            case text_align::left:
                return "left";
            case text_align::center:
                return "center";
            case text_align::right:
                return "right";
            }
            TAV_UNREACHABLE();
        }
    } // namespace

    label::label()
        : m_font_family("Default")
        , m_font_size(12.0f)
        , m_font_color(math::colors::k_white)
        , m_text_align(text_align::left)
        , m_wrap_words(false)
        , m_edit()
        , m_dpi_multiplier(1.0f)
        , m_rows(0)
        , m_columns(0)
        , m_dirty_family(true)
        , m_dirty_size(true)
        , m_dirty_color(true)
        , m_dirty_text(true)
        , m_text_style()
        , m_text()
    {
        m_edit.set_text("Label");
        m_text.set_text_align(m_text_align);
    }

    label::~label() noexcept
    {
    }

    void label::set_text(core::string_view str)
    {
        m_edit.set_text(str);
        m_dirty_text = true;
        invalidate_layout();
    }

    core::string_view label::text() const noexcept
    {
        return m_edit.text();
    }

    void label::set_rows(int32 rows)
    {
        if (m_rows == rows) {
            return;
        }
        m_rows = rows;
        invalidate_layout();
    }

    int32 label::rows() const noexcept
    {
        return m_rows;
    }

    void label::set_columns(int32 columns)
    {
        if (m_columns == columns) {
            return;
        }
        m_columns = columns;
        invalidate_layout();
    }

    int32 label::columns() const noexcept
    {
        return m_columns;
    }

    void label::set_text_alignment(text_align align) noexcept
    {
        if (m_text_align == align) {
            return;
        }
        m_text_align = align;

        // The position of the block is applied in draw(), only the alignment of the lines
        // needs a new layout, and rich_text skips it if the value did not change.
        // The size of the text does not depend on the alignment, so the layout of the widget stays valid.
        m_text.set_text_align(align);
    }

    text_align label::text_alignment() const noexcept
    {
        return m_text_align;
    }

    void label::set_font_family(core::string_view family)
    {
        if (core::string_view(m_font_family) == family) {
            return;
        }
        m_font_family = family;
        m_dirty_family = true;
        invalidate_layout();
    }

    core::string_view label::font_family() const noexcept
    {
        return m_font_family;
    }

    void label::set_font_size(float size) noexcept
    {
        if (m_font_size == size) {
            return;
        }
        m_font_size = size;
        m_dirty_size = true;
        invalidate_layout();
    }

    float label::font_size() const noexcept
    {
        return m_font_size;
    }

    float label::line_height() const noexcept
    {
        if (!m_text_style.font) {
            return 0.0f;
        }
        const auto& m = m_text_style.font->get_font_metrics();
        return (std::abs(m.ascent_y) + std::abs(m.descent_y)) * m_font_size * m_dpi_multiplier;
    }

    float label::cell_width() const noexcept
    {
        if (!m_text_style.font) {
            return 0.0f;
        }
        return m_text_style.font->get_font_metrics().max_glyph_width * m_font_size * m_dpi_multiplier;
    }

    void label::set_font_color(math::color32 color) noexcept
    {
        // The color does not change the size, the layout stays valid
        if (m_font_color != color) {
            m_font_color = color;
            m_dirty_color = true;
        }
    }

    math::color32 label::font_color() const noexcept
    {
        return m_font_color;
    }

    void label::set_word_wrap(bool enabled) noexcept
    {
        if (m_wrap_words == enabled) {
            return;
        }
        m_wrap_words = enabled;
        invalidate_layout();
    }

    bool label::word_wrap() const noexcept
    {
        return m_wrap_words;
    }

    math::vec2 label::measure_content(ui_context& ctx, math::vec2 content_avail) noexcept
    {
        if (m_columns > 0) {
            if (const float w = static_cast<float>(m_columns) * cell_width(); w > 0.0f) {
                content_avail.x = w;
            }
        }

        m_dpi_multiplier = ctx.pt_to_dp(1.0f);
        // The font needs ctx, so the glyphs are built here and measure_content() has seen the old ones.
        // The layout is invalidated, the next layout measures the new text.
        if (update_text(ctx)) {
            invalidate_layout();
        }

        // rich_text lays out again only if the text or one of these parameters changed
        m_text.set_line_wrap_width(m_wrap_words ? content_avail.width : -1.0f);
        auto content_size = m_text.layout().size();

        auto size = math::vec2{content_size.x, std::max(content_size.y, line_height())};

        if (m_columns > 0) {
            size.x = static_cast<float>(m_columns) * cell_width();
        }
        if (m_rows > 0) {
            size.y = static_cast<float>(m_rows) * line_height();
        }
        return size;
    }

    void label::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        widget::draw(ctx, state);

        if (state.has_flag(visual_state::debug_show_info)) {
            // clang-format off
            ctx.overlay().header("Label").ln()
                .label("Font:").val_str(m_font_family).text("; ").val(m_font_size).text("pt;").text(" line height: ").val(line_height()).ln()
                .label("Text:").text("Align: ").val_enum(to_string(m_text_align)).text("; Wrap words: ").val(m_wrap_words).ln()
                .label("Bounds:").val(m_text.bounds()).text("; Size: ").val_size(m_text.bounds().size()).ln()
                .label("Origin offset:").val_pos(m_origin_offset).ln()
                .label("String: ").text("String size: ").val(m_edit.text().size()).text("; Glyphs count: ").val(m_text.glyphs().size()).ln()
                .label("Lines count: ").val(lines().size()).ln(2);
            // clang-format on
        }

        if (m_text.empty()) {
            return;
        }

        if (m_dirty_color) {
            m_text_style.color = m_font_color;
            m_dirty_color = false;
            m_text.set_text_color(m_font_color);
        }

        const auto origin = text_origin();

        const auto bb = bounds();
        ctx.ui_renderer().push_scissor_rect(bb);
        ctx.painter().draw_text(glyphs(), lines(), origin, bb);
        ctx.ui_renderer().pop_scissor_rect();

        if (state.has_flag(visual_state::debug_hovered)) {
            ctx.painter().draw_debug_text_bounds(glyphs(), lines(), origin, bb, ctx.ui_bounds());
        }
    }

    const renderer::text_archetype& label::glyphs() const noexcept
    {
        return m_text.glyphs();
    }

    const renderer::text_lines_archetype& label::lines() const noexcept
    {
        return m_text.lines();
    }

    void label::set_origin_offset(math::vec2 offset) noexcept
    {
        m_origin_offset = offset;
    }

    math::vec2 label::origin_offset() const noexcept
    {
        return m_origin_offset;
    }

    aabb2 label::text_bounds() const noexcept
    {
        const auto bounds = m_text.bounds();
        const auto free_space = content_box().size() - bounds.size();

        const auto offset = math::vec2(
            std::max(0.0f, free_space.x) * align_factor(m_text_align),
            std::max(0.0f, free_space.y) * 0.0f
        );

        return {bounds.min + offset, bounds.max + offset};
    }

    math::vec2 label::text_origin() const noexcept
    {
        const auto bounds = m_text.bounds();
        const auto free_space = content_box().size() - bounds.size();

        const auto offset = math::vec2(
            std::max(0.0f, free_space.x) * align_factor(m_text_align),
            std::max(0.0f, free_space.y) * 0.0f
        );

        return content_box().min + offset - bounds.min + m_origin_offset;
    }

    text_edit& label::editor() noexcept
    {
        return m_edit;
    }

    const text_edit& label::editor() const noexcept
    {
        return m_edit;
    }

    bool label::commit_edit(bool modified)
    {
        if (modified) {
            m_dirty_text = true;
            invalidate_layout();
        }
        return modified;
    }

    bool label::update_text(ui_context& ctx)
    {
        // A change of the color alone does not change the size of the text
        const bool changes_size = m_dirty_family || m_dirty_size || m_dirty_text;

        if (m_dirty_family) {
            m_text_style.font = ctx.load_font(m_font_family);
            m_dirty_family = false;
            m_dirty_text = true;
        }

        if (m_dirty_size) {
            m_text_style.size = m_font_size * m_dpi_multiplier;
            m_dirty_size = false;
            m_dirty_text = true;
        }

        if (m_dirty_color) {
            m_text_style.color = m_font_color;
            m_dirty_color = false;
            m_dirty_text = true;
        }

        if (!m_dirty_text) {
            return false;
        }
        m_dirty_text = false;

        // rich_text requires a font: if the family was not found, nothing is drawn
        if (m_text_style.font) {
            m_text.set_default_text_style(m_text_style);
            m_text.set_text(m_edit.text(), m_text_style);
        } else {
            m_text.set_default_text_style({.font = ctx.default_font(), .size = m_text_style.size, .color = m_text_style.color});
            m_text.clear();
        }

        return changes_size;
    }

} // namespace tavros::ui
