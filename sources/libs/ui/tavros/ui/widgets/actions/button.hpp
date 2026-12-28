#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/widgets/display/label.hpp>

namespace tavros::ui
{

    /**
     * @brief Push button: a panel with a centered label inside.
     *
     * @details The label is created in the constructor and is the only child of the button.
     *          Use label() to change the text and the font.
     *          The background color depends on the state: normal, hovered, pressed, disabled.
     */
    class button : public panel
    {
    public:
        using click_handler = std::function<void(button&)>;

        explicit button();
        ~button() noexcept override = default;

        void set_text(core::string_view text);

        core::string_view text() const noexcept;

        /// @brief Label inside the button.
        ui::label& label() noexcept;

        /// @brief Label inside the button.
        const ui::label& label() const noexcept;

        /// @brief Sets the handler that is called when the button is clicked.
        void set_on_click(click_handler handler);

        void on_draw(draw_context& ctx, visual_state state) const override;

        bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        ui::label m_label; // owned by the hierarchy, lives as long as the button

        click_handler m_on_click;
    };

} // namespace tavros::ui
