#include <tavros/ui/widgets/structural/separator.hpp>

#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    separator::separator(orientation_axis orient) noexcept
        : m_orient(orient)
        , m_thickness(k_separator_default_thickness)
        , m_spacing(k_separator_default_spacing)
    {
        update_geometry();
        set_vertical_alignment(alignment::stretch);
        set_horizontal_alignment(alignment::stretch);
        set_surface_role(surface_role::fill);
    }

    void separator::set_orientation(orientation_axis orient) noexcept
    {
        if (m_orient == orient) {
            return;
        }
        m_orient = orient;
        update_geometry();
    }

    orientation_axis separator::orientation() const noexcept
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

    void separator::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            // clang-format off
            ctx.overlay().header("Separator").ln()
                .label("Spacing:").val(m_spacing).ln()
                .label("Thickness:").val(m_thickness).ln()
                .label("Orientation:").val_enum(to_string(orientation())).ln(2);
            // clang-format on
        }
    }

    void separator::update_geometry() noexcept
    {
        // The size across the line is fixed, along the line it is made by measure_content().
        // The margin is (horizontal, vertical): the space is across the line.
        if (m_orient == orientation_axis::horizontal) {
            set_size(math::vec2(0.0f, m_thickness));
            set_margin(thickness4(0.0f, m_spacing));
        } else {
            set_size(math::vec2(m_thickness, 0.0f));
            set_margin(thickness4(m_spacing, 0.0f));
        }
        set_padding(0.0f);
    }

} // namespace tavros::ui
