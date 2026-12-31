#include <tavros/ui/widgets/input/checkbox.hpp>

namespace tavros::ui
{

    checkbox::checkbox()
    {
        set_surface_role(surface_role::item);
    }

    void checkbox::set_checked(bool checked)
    {
        if (is_checked() == checked) {
            return;
        }

        icon().set_icon(checked ? icon_kind::check : icon_kind::none);
        if (m_on_toggled) {
            m_on_toggled(*this);
        }
    }

    bool checkbox::is_checked() const noexcept
    {
        return icon().kind() == icon_kind::check;
    }

    void checkbox::set_on_toggled(toggle_handler handler)
    {
        m_on_toggled = std::move(handler);
    }

    bool checkbox::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool checkbox::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool checkbox::on_mouse_click(const mouse_click_event_args&)
    {
        set_checked(!is_checked());
        return true;
    }

} // namespace tavros::ui
