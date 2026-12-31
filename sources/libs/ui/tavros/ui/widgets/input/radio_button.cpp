#include <tavros/ui/widgets/input/radio_button.hpp>

namespace tavros::ui
{

    namespace
    {
        /// The only place that recognizes a radio button among the siblings
        // TODO: remove RTTI
        radio_button* as_radio_button(widget* w) noexcept
        {
            return dynamic_cast<radio_button*>(w);
        }

        /// Calls f for every radio button of the group except self, stops when f returns true
        template<class F>
        radio_button* find_in_siblings(radio_button& self, F&& f) noexcept
        {
            for (auto* w = self.prev(); w != nullptr; w = w->prev()) {
                if (auto* rb = as_radio_button(w); rb && f(*rb)) {
                    return rb;
                }
            }

            for (auto* w = self.next(); w != nullptr; w = w->next()) {
                if (auto* rb = as_radio_button(w); rb && f(*rb)) {
                    return rb;
                }
            }

            return nullptr;
        }
    } // namespace

    radio_button::radio_button()
    {
        set_surface_role(surface_role::item);
        icon().set_round_background(true);
    }

    void radio_button::set_checked(bool checked)
    {
        if (is_checked() == checked) {
            return;
        }

        if (!checked) {
            icon().set_icon(icon_kind::none);
            return;
        }

        find_in_siblings(*this, [](radio_button& rb) {
            rb.icon().set_icon(icon_kind::none);
            return false; // all of them
        });
        icon().set_icon(icon_kind::dot);
        if (m_on_checked) {
            m_on_checked(*this);
        }
    }

    bool radio_button::is_checked() const noexcept
    {
        return icon().kind() == icon_kind::dot;
    }

    radio_button* radio_button::checked_in_group() noexcept
    {
        if (is_checked()) {
            return this;
        }

        return find_in_siblings(*this, [](radio_button& rb) { return rb.is_checked(); });
    }

    void radio_button::set_on_checked(checked_handler handler)
    {
        m_on_checked = std::move(handler);
    }

    bool radio_button::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool radio_button::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool radio_button::on_mouse_click(const mouse_click_event_args&)
    {
        set_checked(true);
        return true;
    }

} // namespace tavros::ui
