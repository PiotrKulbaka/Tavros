#include <tavros/ui/widgets/display/icon_view.hpp>

#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    icon_view::icon_view(ui::icon_kind icon)
        : m_kind(icon)
    {
        set_size(k_icon_view_default_size);
        set_surface_role(surface_role::control);
        set_padding(0.0f);
    }

    void icon_view::set_icon(ui::icon_kind icon) noexcept
    {
        m_kind = icon;
    }

    icon_kind icon_view::kind() const noexcept
    {
        return m_kind;
    }

    void icon_view::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);

        ctx.painter().draw_icon(ctx, m_kind, content_box(), state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            ctx.overlay().header("Icon view").ln().label("Icon:").val(to_string(m_kind)).ln(2);
        }
    }

} // namespace tavros::ui
