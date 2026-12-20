#include <tavros/ui/static/separator.hpp>

namespace tavros::ui
{

    namespace
    {
        core::string_view to_string(separator_orient orient) noexcept
        {
            switch (orient) {
            case separator_orient::horizontal:
                return "horizontal";
            case separator_orient::vertical:
                return "vertical";
            }
            TAV_UNREACHABLE();
        }
    } // namespace

    separator::separator(core::string_view name, separator_orient orient) noexcept
        : panel(name)
        , m_orient(orient)
        , m_thickness(k_separator_default_thickness)
        , m_spacing(k_separator_default_spacing)
    {
        set_background_color(k_separator_default_color);
        update_geometry();
    }

    void separator::set_orientation(separator_orient orient) noexcept
    {
        if (m_orient == orient) {
            return;
        }
        m_orient = orient;
        update_geometry();
    }

    separator_orient separator::orientation() const noexcept
    {
        return m_orient;
    }

    void separator::set_thickness(float thickness) noexcept
    {
        if (m_thickness == thickness) {
            return;
        }
        m_thickness = thickness;
        update_geometry();
    }

    float separator::thickness() const noexcept
    {
        return m_thickness;
    }

    void separator::set_spacing(float spacing) noexcept
    {
        if (m_spacing == spacing) {
            return;
        }
        m_spacing = spacing;
        update_geometry();
    }

    float separator::spacing() const noexcept
    {
        return m_spacing;
    }

    void separator::set_color(math::color32 color) noexcept
    {
        set_background_color(color);
    }

    math::color32 separator::color() const noexcept
    {
        return background_color();
    }

    void separator::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        panel::draw(ctx, state);

        if (state.has_flag(visual_state::debug_show_info)) {
            ctx.overlay().header("Separator").ln().label("Spacing:").val(m_spacing).ln().label("Thickness:").val(m_thickness).ln().label("Orientation:").val_enum(to_string(orientation())).ln(2);
        }
    }

    math::vec2 separator::measure_content(ui_context&, math::vec2 content_avail) noexcept
    {
        const bool  horizontal = m_orient == separator_orient::horizontal;
        const float avail = horizontal ? content_avail.x : content_avail.y;

        // When the space is not limited the line has no length yet
        const float length = (std::isfinite(avail) && avail < k_max_ui_size) ? avail : 0.0f;

        return horizontal ? math::vec2(length, 0.0f) : math::vec2(0.0f, length);
    }

    void separator::update_geometry() noexcept
    {
        // The size across the line is fixed, along the line it is made by measure_content().
        // The margin is (horizontal, vertical): the space is across the line.
        if (m_orient == separator_orient::horizontal) {
            set_size(math::vec2(0.0f, m_thickness));
            set_margin(thickness4(0.0f, m_spacing));
        } else {
            set_size(math::vec2(m_thickness, 0.0f));
            set_margin(thickness4(m_spacing, 0.0f));
        }
    }

} // namespace tavros::ui
