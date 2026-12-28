#include <tavros/ui/widgets/display/mark_indicator.hpp>

#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    mark_indicator::mark_indicator()
        : m_kind(icon_kind::none)
        , m_is_round(false)
    {
        set_size(k_mark_indicator_default_size);
        set_surface_role(surface_role::control);
        set_padding(0.0f);
    }

    void mark_indicator::set_round(bool round) noexcept
    {
        m_is_round = round;
    }

    void mark_indicator::set_icon(icon_kind icon) noexcept
    {
        m_kind = icon;
    }

    icon_kind mark_indicator::icon() const noexcept
    {
        return m_kind;
    }

    void mark_indicator::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, m_is_round ? state | visual_state_flags::round : state);

        ctx.painter().draw_icon(ctx, m_kind, content_box(), state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            ctx.overlay().header("Mark indicator").ln().label("Icon:").val(to_string(m_kind)).ln(2);
        }
    }

} // namespace tavros::ui
