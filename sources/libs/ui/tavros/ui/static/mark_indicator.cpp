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

    mark_indicator::mark_indicator()
        : m_mark(mark_kind::none)
        , m_is_round(false)
    {
        set_size(k_mark_indicator_default_size);
        set_surface_role(surface_role::control);
    }

    void mark_indicator::set_round(bool round) noexcept
    {
        m_is_round = round;
    }

    void mark_indicator::set_mark(mark_kind kind) noexcept
    {
        m_mark = kind;
    }

    mark_kind mark_indicator::mark() const noexcept
    {
        return m_mark;
    }

    void mark_indicator::draw(ui_context& ctx, visual_state state)
    {
        panel::draw(ctx, m_is_round ? state | visual_state_flags::round : state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            ctx.overlay().header("Mark indicator").ln().label("Mark:").val(to_string(m_mark)).ln(2);
        }

        switch (m_mark) {
        case mark_kind::none:
            break;
        case mark_kind::check:
            ctx.painter().draw_icon(ctx, icon_type::check, content_box(), state);
            break;
        case mark_kind::dash:
            ctx.painter().draw_icon(ctx, icon_type::dash, content_box(), state);
            break;
        case mark_kind::dot:
            ctx.painter().draw_icon(ctx, icon_type::dot, content_box(), state);
            break;
        }
    }

} // namespace tavros::ui
