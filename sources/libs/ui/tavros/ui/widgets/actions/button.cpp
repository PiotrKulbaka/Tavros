#include <tavros/ui/widgets/actions/button.hpp>

namespace tavros::ui
{

    button::button()
    {
        icon().set_visible(false);
        set_surface_role(surface_role::control);
    }

    void button::set_on_click(click_handler handler)
    {
        m_on_click = std::move(handler);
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
