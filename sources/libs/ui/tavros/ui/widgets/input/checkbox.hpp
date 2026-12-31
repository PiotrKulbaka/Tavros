#pragma once

#include <tavros/ui/widgets/display/labeled_icon.hpp>

namespace tavros::ui
{

    /// @brief Clickable labeled_icon where the icon is the check mark.
    class checkbox : public labeled_icon
    {
    public:
        using toggle_handler = std::function<void(checkbox&)>;

        checkbox();
        ~checkbox() noexcept override = default;

        /// @brief Sets the state. The handler is called if the state changed.
        void set_checked(bool checked);

        [[nodiscard]] bool is_checked() const noexcept;

        /// @brief Sets the handler that is called when the state changes.
        void set_on_toggled(toggle_handler handler);

        [[nodiscard]] bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        toggle_handler m_on_toggled;
    };

} // namespace tavros::ui
