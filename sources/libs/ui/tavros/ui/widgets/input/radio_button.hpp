#pragma once

#include <tavros/ui/widgets/display/labeled_icon.hpp>

namespace tavros::ui
{

    /**
     * @brief Clickable labeled_icon where the icon is the dot of the selected item.
     *        The radio buttons that are siblings (children of the same parent) form a group:
     *        only one of them is checked. A click on the checked one does nothing.
     */
    class radio_button : public labeled_icon
    {
    public:
        using checked_handler = std::function<void(radio_button&)>;

        radio_button();
        ~radio_button() noexcept override = default;

        /**
         * @brief Sets the state. Checking unchecks the other radio buttons of the group,
         *        they get no notification. The handler is called when this one becomes checked.
         */
        void set_checked(bool checked);

        [[nodiscard]] bool is_checked() const noexcept;

        /// @brief Returns the checked radio button of the group (this one or a sibling), nullptr if there is none.
        [[nodiscard]] radio_button* checked_in_group() noexcept;

        /// @brief Sets the handler that is called when the radio button becomes checked.
        void set_on_checked(checked_handler handler);

        [[nodiscard]] bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        checked_handler m_on_checked;
    };

} // namespace tavros::ui
