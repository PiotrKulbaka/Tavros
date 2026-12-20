#pragma once

#include <tavros/ui/static/mark_indicator.hpp>

#include <tavros/ui/static/panel.hpp>
#include <tavros/ui/static/label.hpp>

#include <functional>

namespace tavros::ui
{

    /**
     * @brief Radio button: a panel with a round indicator and a label next to it.
     *        The radio buttons that are siblings (children of the same parent) form a group: only one
     *        of them is checked. A click on an unchecked radio button checks it and unchecks the others,
     *        a click on the checked one does nothing. Use label() to change the text and the font,
     *        indicator() to change the size and the style of the disc.
     */
    class radio_button : public panel
    {
    public:
        using checked_handler = std::function<void(radio_button&)>;

        explicit radio_button();
        ~radio_button() noexcept override = default;

        void set_text(core::string_view text);

        core::string_view text() const noexcept;

        /// @brief Label next to the indicator.
        ui::label& label() noexcept;

        /// @brief Label next to the indicator.
        const ui::label& label() const noexcept;

        /// @brief Indicator on the left of the label.
        ui::mark_indicator& indicator() noexcept;

        /// @brief Indicator on the left of the label.
        const ui::mark_indicator& indicator() const noexcept;

        /**
         * @brief Checks or unchecks the radio button.
         * @details Checking unchecks the other radio buttons of the group, they get no notification.
         *          The handler is called when this radio button becomes checked.
         */
        void set_checked(bool checked);

        /// @brief Returns true if the radio button is checked.
        bool is_checked() const noexcept;

        /// @brief Returns the checked radio button of the group (this one or a sibling), nullptr if there is none.
        radio_button* checked_in_group() noexcept;

        /// @brief Sets the handler that is called when the radio button becomes checked.
        void set_on_checked(checked_handler handler);

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

        bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        /// @brief Unchecks the other radio buttons of the group without notifications.
        void uncheck_siblings() noexcept;

    private:
        ui::mark_indicator m_indicator; // owned by the hierarchy, lives as long as the radio button
        ui::label          m_label;

        checked_handler m_on_checked;

        state_colors_t m_text_style;
    };

} // namespace tavros::ui
