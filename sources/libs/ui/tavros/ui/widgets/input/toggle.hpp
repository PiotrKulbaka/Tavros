#pragma once

#include <tavros/ui/widgets/widget.hpp>

namespace tavros::ui
{

    /**
     * @brief Toggle switch: a pill shaped track with a round thumb that slides between the sides.
     */
    class toggle : public widget
    {
    public:
        using toggle_handler = std::function<void(toggle&)>;

        toggle();
        ~toggle() noexcept override = default;

        /// @brief Sets whether the toggle is on. The handler is called if the state changed.
        void set_checked(bool checked);

        /// @brief Returns true if the toggle is on.
        bool is_checked() const noexcept;

        /// @brief Sets the handler that is called when the state of the toggle changed.
        void set_on_toggled(toggle_handler handler);

        bool supports(widget_capability capability) const noexcept override;

        void on_update(update_context& ctx) override;
        void on_draw(draw_context& ctx, visual_state state) const override;

        bool on_mouse_down(const mouse_down_event_args& args) override;
        bool on_mouse_click(const mouse_click_event_args& args) override;

    private:
        bool  m_checked = false;
        bool  m_updated = false; // no animation for the state set before the first frame
        float m_position = 0.0f; // thumb position: 0 - off, 1 - on

        toggle_handler m_on_toggled;
    };

} // namespace tavros::ui
