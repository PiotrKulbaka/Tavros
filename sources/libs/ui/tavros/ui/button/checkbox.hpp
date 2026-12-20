#pragma once

#include <tavros/ui/static/mark_indicator.hpp>
#include <tavros/ui/static/label.hpp>

#include <functional>

namespace tavros::ui
{

    /**
     * @brief Check box: a panel with a squared indicator and a label next to it.
     *        Use label() to change the text and the font, indicator() to change the
     *        size and the style of the disc.
     */
    class checkbox : public panel
    {
    public:
        using toggle_handler = std::function<void(checkbox&)>;

        explicit checkbox();
        ~checkbox() noexcept override = default;

        void set_text(core::string_view text);

        core::string_view text() const noexcept;

        /// @brief Label next to the indicator.
        ui::label& label() noexcept;

        /// @brief Label next to the indicator.
        const ui::label& label() const noexcept;

        /// @brief Indicator on the left of the label.
        mark_indicator& indicator() noexcept;

        /// @brief Indicator on the left of the label.
        const mark_indicator& indicator() const noexcept;

        /// @brief Sets whether the checkbox is checked. The handler is called if the state changed.
        void set_checked(bool checked);

        /// @brief Returns true if the checkbox is checked.
        bool is_checked() const noexcept;

        /// @brief Sets the handler that is called when the state of the checkbox changed.
        void set_on_toggled(toggle_handler handler);

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

        bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        mark_indicator m_indicator; // owned by the hierarchy, lives as long as the checkbox
        ui::label      m_label;

        toggle_handler m_on_toggled;

        state_colors_t m_text_style;
    };

} // namespace tavros::ui
