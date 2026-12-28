#include <tavros/ui/widgets/structural/panel.hpp>

#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    panel::panel() noexcept
        : m_role(surface_role::container)
    {
        set_padding(k_widgets_default_padding);
        set_margin(k_widgets_default_margin);
    }

    void panel::set_surface_role(ui::surface_role role) noexcept
    {
        m_role = role;
    }

    surface_role panel::surface_role() const noexcept
    {
        return m_role;
    }

    void panel::on_draw(draw_context& ctx, visual_state state) const
    {
        auto surface_state = state | surface_role_to_visual_state_flag(m_role);
        ctx.painter().draw_surface(ctx, bounds(), surface_state);

        widget::on_draw(ctx, state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            // clang-format off
            ctx.overlay().header("Panel:").ln()
                .label("Surface role").val_enum(to_string(m_role)).ln(2);
            // clang-format on
        }
    }

} // namespace tavros::ui
