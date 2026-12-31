#pragma once

#include <tavros/ui/widgets/display/labeled_icon.hpp>

namespace tavros::ui
{

    /// @brief Clickable labeled_icon with a control surface.
    class button : public labeled_icon
    {
    public:
        using click_handler = std::function<void(button&)>;

    public:
        button();
        ~button() noexcept override = default;

        /// @brief Sets the handler that is called when the button is clicked.
        void set_on_click(click_handler handler);

        [[nodiscard]] bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        click_handler m_on_click;
    };

} // namespace tavros::ui
