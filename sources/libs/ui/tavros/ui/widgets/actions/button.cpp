#include <tavros/ui/widgets/actions/button.hpp>

namespace tavros::ui
{

    button::button()
    {
        m_label.set_text_alignment(text_align::center);
        m_label.set_horizontal_alignment(alignment::center);
        m_label.set_vertical_alignment(alignment::center);
        add_child(&m_label);
        set_surface_role(surface_role::control);
    }

    void button::set_text(core::string_view text)
    {
        m_label.set_text(text);
    }

    core::string_view button::text() const noexcept
    {
        return label().text();
    }

    ui::label& button::label() noexcept
    {
        return m_label;
    }

    const ui::label& button::label() const noexcept
    {
        return m_label;
    }

    void button::set_on_click(click_handler handler)
    {
        m_on_click = std::move(handler);
    }

    void button::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);
    }

    bool button::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool button::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool button::on_mouse_click(const mouse_click_event_args&)
    {
        if (m_on_click) {
            m_on_click(*this);
        }
        return true;
    }

} // namespace tavros::ui
