#include <tavros/ui/widgets/input/dropdown_item.hpp>

namespace tavros::ui
{
    dropdown_item::dropdown_item(core::string_view text)
    {
        set_content_flow(content_flow::right_to_left);
        set_horizontal_alignment(alignment::stretch);
        set_surface_role(surface_role::item);
        icon().show_background(false);
        icon().show_border(false);
        set_text(text);
    }

    void dropdown_item::set_selected(bool selected) noexcept
    {
        m_selected = selected;
        icon().set_icon(selected ? icon_kind::check : icon_kind::none);
    }

    bool dropdown_item::is_selected() const noexcept
    {
        return m_selected;
    }

    void dropdown_item::set_on_clicked(click_handler handler)
    {
        m_on_clicked = std::move(handler);
    }

    void dropdown_item::on_draw(draw_context& ctx, visual_state state) const
    {
        if (m_selected) {
            state = state | visual_state_flags::selected;
        }
        labeled_icon::on_draw(ctx, state);
    }

    bool dropdown_item::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool dropdown_item::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool dropdown_item::on_mouse_click(const mouse_click_event_args&)
    {
        if (m_on_clicked) {
            m_on_clicked();
        }
        return true;
    }

} // namespace tavros::ui
