#pragma once

#include <tavros/ui/input/events.hpp>
#include <tavros/ui/view.hpp>

namespace tavros::ui
{

    /**
     * @brief Routes input events to the appropriate views.
     *
     * @details
     * Keeps the input interaction state of a view hierarchy and decides which view
     * receives each input event.
     *
     * Mouse:
     * - The hovered view is the topmost visible clickable view under the cursor.
     * - The first pressed button captures the hovered view. Until all buttons are
     *   released, mouse events go only to the captured view. If the press did not
     *   capture a view (empty space or a disabled view), no view receives them.
     * - A click happens when the first pressed button is released over the captured
     *   view and no other button was pressed meanwhile. A second click of the same
     *   button on the same view, close in time and position, is a double click.
     * - A disabled view is hovered (receives enter and leave) and blocks the views
     *   below it, but receives no buttons, movement or wheel.
     *
     * Keyboard:
     * - Keyboard events go to the view with keyboard focus.
     * - A press of the first mouse button moves the focus to the pressed view, or
     *   clears it if that view cannot take the focus.
     *
     * The states of Shift, Ctrl and Alt are tracked from key events and passed with
     * mouse button, movement, wheel and key events.
     *
     * @note The router does not own the views. forget() must be called before a view
     *       referenced by the router is removed.
     */
    class input_router : core::nonmovable, core::noncopyable
    {
    public:
        input_router() noexcept = default;
        ~input_router() noexcept = default;

        /**
         * @brief Processes an input event and routes it to the appropriate view.
         *
         * @param root Root of the view hierarchy used for hit testing, can be nullptr.
         * @param e Input event to process.
         *
         * @details Before the event is processed, the capture, the hover and the focus
         *          are released from views which can no longer hold them. Unsupported
         *          event types are ignored.
         *
         * @note The caller decides which events are passed while the window is inactive,
         *       but the deactivation event itself must be passed.
         * @note The root view must remain valid for the duration of this call, event
         *       handlers must not destroy it. The handlers must not throw.
         */
        void process_input_event(view* root, const input::event_args& e) noexcept;

        /**
         * @brief Sets the view that receives keyboard input.
         *
         * @param v View to receive keyboard input, or nullptr to clear the focus.
         *
         * @details If the view is not focusable, or the view or one of its parents is
         *          hidden or disabled, the focus is cleared. The previous view receives
         *          on_focus_lost(), then the new one receives on_focus_gained().
         *
         * @note The next mouse press can move the focus again.
         */
        void set_keyboard_focus(view* v);

        /**
         * @brief Removes the references to a view and its descendants from the router.
         *
         * @param subtree Root of the subtree that is about to be removed, can be nullptr.
         *
         * @details Clears the hover, capture, keyboard focus and click tracking which
         *          refer to the subtree. No event handlers are called. The pressed
         *          buttons are kept, so no view receives mouse events until they are
         *          released.
         *
         * @note Must be called before the subtree is removed or destroyed. Hiding or
         *       disabling a view does not require this call.
         */
        void forget(const view* subtree) noexcept;

        /**
         * @brief Returns the hovered view as of the last processed event.
         *
         * @return Hovered view, which can be disabled, or nullptr. While a button is
         *         held, only the captured view can be hovered.
         */
        view* hovered() const noexcept;

        /**
         * @brief Returns the view currently holding the mouse capture.
         *
         * @return Captured view, or nullptr. nullptr does not mean that no button is
         *         held: the press could miss all views, or the view could lose the capture.
         */
        view* captured() const noexcept;

        /**
         * @brief Returns the view currently receiving keyboard input.
         * @return Keyboard-focused view, or nullptr if no view has focus.
         */
        view* keyboard_focus() const noexcept;

    private:
        /// @brief Handles a button press: chooses the captured view, moves the focus, counts clicks.
        void mouse_down(view* root, const mouse_down_event_args& e);

        /// @brief Updates the hover and delivers the movement.
        void mouse_move(view* root, const mouse_move_event_args& e);

        /// @brief Delivers a button release and, after the last button, a click if it happened.
        void mouse_up(view* root, const mouse_up_event_args& e);

        /// @brief Updates the hover and delivers the wheel.
        void mouse_wheel(view* root, const mouse_wheel_event_args& e);

        /// @brief The system took the mouse away: cancels the whole press, no releases are expected.
        void mouse_capture_lost(const mouse_capture_lost_event_args& e);

        /// @brief Notifies the captured view and releases it, the buttons stay pressed.
        void drop_capture(event_time_us timestamp);

        /// @brief Window deactivation: cancels the press, clears the hover, focus and modifiers.
        void deactivate(event_time_us timestamp);

        /// @brief Releases hidden or disabled views from capture and focus, hidden views from hover.
        void validate(event_time_us timestamp);

        /// @brief Captured view while a button is held, otherwise the hovered enabled view. Can be nullptr.
        view* mouse_target() const noexcept;

        /// @brief Finds the view to hover, while a button is held only the captured one is considered.
        void update_hover(view* root, math::vec2 pos, event_time_us timestamp);

        /// @brief Changes the hovered view and sends leave and enter.
        void set_hovered(view* v, math::vec2 pos, event_time_us timestamp);

        /// @brief Returns 2 for a double click, otherwise 1. m_captured must be already chosen.
        uint8 count_click(const mouse_down_event_args& e) const noexcept;

        /// @brief Updates the state of the modifiers, other keys are ignored.
        void track_modifier(keyboard_key key, bool down) noexcept;

        /// @brief Returns the currently held modifiers.
        key_modifiers modifiers() const noexcept;

    private:
        /// @brief Tracks a mouse press that may become a click.
        struct press_t
        {
            view*         target = nullptr;
            mouse_button  button = mouse_button::none; // none: there is no press
            event_time_us timestamp{};
            math::vec2    pos;
            uint8         click_count = 0;
        };

        view* m_hovered = nullptr;        ///< View currently under the mouse cursor.
        view* m_captured = nullptr;       ///< View currently holding mouse capture.
        view* m_keyboard_focus = nullptr; ///< View currently receiving keyboard input.

        press_t m_press;                  ///< Current press, reset when it can no longer become a click.
        press_t m_last_click;             ///< Previous click, used for double-click detection.

        uint32 m_pressed = 0;             ///< Bitmask of currently pressed mouse buttons.
        uint8  m_modifier_keys = 0;       ///< Bitmask of currently pressed modifier keys.
    };

} // namespace tavros::ui
