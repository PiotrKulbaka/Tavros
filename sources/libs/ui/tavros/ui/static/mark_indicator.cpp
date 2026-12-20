#include <tavros/ui/static/mark_indicator.hpp>

#include <algorithm>

namespace tavros::ui
{

    namespace
    {
        core::string_view to_string(mark_kind kind)
        {
            switch (kind) {
            case mark_kind::none:
                return "none";
            case mark_kind::check:
                return "check";
            case mark_kind::dash:
                return "dash";
            case mark_kind::dot:
                return "dot";
            }
            TAV_UNREACHABLE();
        }
    } // namespace

    mark_indicator::mark_indicator(core::string_view name)
        : panel(name)
        , m_mark(mark_kind::none)
        , m_is_bg_square(true)
    {
        m_unchecked_style = mark_style_t{
            k_mark_indicator_unchecked_default_background_colors,
            k_mark_indicator_unchecked_default_border_colors,
            k_mark_indicator_unchecked_default_mark_colors
        };
        m_checked_style = mark_style_t{
            k_mark_indicator_checked_default_background_colors,
            k_mark_indicator_checked_default_border_colors,
            k_mark_indicator_checked_default_mark_colors
        };
        set_border(k_mark_indicator_default_border_thickness);
        set_diameter(k_mark_indicator_default_size);
    }

    void mark_indicator::set_mark_square(bool square) noexcept
    {
        m_is_bg_square = square;
        if (m_is_bg_square) {
            set_border_radius(radius4(m_diameter * 0.2f));
        } else {
            set_border_radius(radius4(m_diameter * 0.5f));
        }
    }

    void mark_indicator::set_diameter(float diameter) noexcept
    {
        m_diameter = diameter;
        set_size(math::vec2(m_diameter, m_diameter));
        set_mark_square(m_is_bg_square);
    }

    void mark_indicator::set_mark(mark_kind kind) noexcept
    {
        m_mark = kind;
    }

    mark_kind mark_indicator::mark() const noexcept
    {
        return m_mark;
    }

    void mark_indicator::set_unchecked_style(const mark_style_t& style) noexcept
    {
        m_unchecked_style = style;
    }

    void mark_indicator::set_checked_style(const mark_style_t& style) noexcept
    {
        m_checked_style = style;
    }

    void mark_indicator::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        const auto& style = m_mark == mark_kind::none ? m_unchecked_style : m_checked_style;

        set_background_color(style.background.get(state));
        set_border_color(style.border.get(state));
        panel::draw(ctx, state);

        if (state.has_flag(visual_state::debug_show_info)) {
            ctx.overlay().header("Mark indicator").ln().label("Mark:").val(to_string(m_mark)).ln(2);
        }

        if (m_mark == mark_kind::none) {
            return;
        }

        auto& r = ctx.ui_renderer();

        const auto  bb = border_box();
        const float size = bb.size().x;
        const auto  color = style.mark.get(state);

        // Points of the mark as a part of the size of the disc
        const auto point = [&](float u, float v) {
            return math::vec2(bb.min.x + size * u, bb.min.y + size * v);
        };
        const float thickness = std::max(size * 0.13f, 1.5f);

        switch (m_mark) {
        case mark_kind::none:
            break;

        case mark_kind::check:
            r.line(point(0.22f, 0.52f), point(0.42f, 0.72f), thickness)
                .fill_color(color)
                .draw();
            r.line(point(0.42f, 0.72f), point(0.78f, 0.30f), thickness)
                .fill_color(color)
                .draw();
            break;

        case mark_kind::dash:
            r.line(point(0.28f, 0.50f), point(0.72f, 0.50f), thickness)
                .fill_color(color)
                .draw();
            break;

        case mark_kind::dot: {
            const float dot = size * 0.5f;
            const auto  c = point(0.5f, 0.5f);
            const auto  dot_box = geometry::aabb2(c.x - dot * 0.5f, c.y - dot * 0.5f, c.x + dot * 0.5f, c.y + dot * 0.5f);
            r.rect(dot_box, radius4(dot * 0.5f)).fill_color(color).draw();
        } break;
        }
    }

} // namespace tavros::ui
