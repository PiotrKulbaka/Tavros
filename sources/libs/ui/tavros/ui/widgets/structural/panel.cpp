#include <tavros/ui/widgets/structural/panel.hpp>

#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    panel::panel() noexcept
        : m_role(surface_role::container)
        , m_show_bg(true)
        , m_show_br(true)
        , m_round_bg(false)
    {
        set_padding(k_widgets_default_padding);
    }

    void panel::set_surface_role(ui::surface_role role) noexcept
    {
        m_role = role;
    }

    void panel::show_background(bool show) noexcept
    {
        m_show_bg = show;
    }

    void panel::show_border(bool show) noexcept
    {
        m_show_br = show;
    }

    void panel::set_round_background(bool round) noexcept
    {
        m_round_bg = round;
    }

    surface_role panel::surface_role() const noexcept
    {
        return m_role;
    }

    void panel::on_draw(draw_context& ctx, visual_state state) const
    {
        state = state | surface_role_to_visual_state_flag(m_role);
        if (!m_show_bg) {
            state = state | visual_state_flags::no_background;
        }
        if (!m_show_br) {
            state = state | visual_state_flags::no_border;
        }
        if (m_round_bg) {
            state = state | visual_state_flags::round_background;
        }
        ctx.painter().draw_surface(ctx, bounds(), state);

        widget::on_draw(ctx, state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            // clang-format off
            ctx.overlay().header("Panel:").ln()
                .label("Surface role").val_enum(to_string(m_role)).ln(2);
            // clang-format on
        }
    }

} // namespace tavros::ui
