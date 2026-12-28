#pragma once

#include <tavros/ui/input/events.hpp>
#include <tavros/ui/widgets/widget.hpp>

namespace tavros::ui
{

    /**
     * @brief Routes input events to the appropriate views.
     *
     * @details
     * Keeps the input interaction state of a widget hierarchy and decides which widget
     * receives each input event.
     *
     * Bubbling:
     * - An event is offered to the target widget first, then to its parents up to the root.
     *   The first handler that returns true handles the event, the parents do not see it.
     * - If the target is disabled (or has a disabled parent), the event is swallowed:
     *   it does not bubble to the enabled parents.
     * - Enter, leave, focus and capture-lost notifications never bubble.
     *
     * Mouse:
     * - The target is the topmost visible widget under the cursor whose accepts_pointer()
     *   returns true. Only the target is hovered: it receives on_mouse_enter, the previous
     *   one receives on_mouse_leave, the parents receive nothing. A widget that does not
     *   accept the pointer is transparent for the mouse, the views below it can be targets.
     *   A widget that handles mouse events must accept the pointer, otherwise it can be
     *   reached only by bubbling from its children.
     * - A press bubbles from the target. The first widget that handles it captures the
     *   mouse. Until all buttons are released, mouse events go only to the captured widget
     *   without bubbling. If nobody handled the press (empty space, a label, a disabled
     *   widget), no widget receives the mouse events until the release.
     * - While a button is held only the captured widget and its descendants are hovered.
     * - A click happens when the first pressed button is released over the captured widget
     *   or its descendants and no other button was pressed meanwhile. A second click of
     *   the same button on the same widget, close in time and position, is a double click.
     * - A disabled widget is hovered (receives enter and leave) and blocks the views
     *   below it, but receives no buttons, movement or wheel.
     *
     * Keyboard:
     * - Keyboard events go to the widget with keyboard focus and bubble to its parents.
     * - A press of the first mouse button moves the focus to the nearest widget that accepts
     *   focus, from the pressed one up to the root, or clears it if there is none.
     *
     * The states of Shift, Ctrl and Alt are tracked from key events and passed with
     * mouse button, movement, wheel and key events.
     *
     * @note The router does not own the views. forget() must be called before a widget
     *       referenced by the router is removed.
     */
    class input_router : core::nonmovable, core::noncopyable
    {
    public:
        input_router() noexcept = default;
        ~input_router() noexcept = default;

        /**
         * @brief Processes an input event and routes it to the appropriate widget.
         *
         * @param root Root of the widget hierarchy used for hit testing, can be nullptr.
         * @param e Input event to process.
         *
         * @details Before the event is processed, the capture, the hover and the focus
         *          are released from views which can no longer hold them. Unsupported
         *          event types are ignored.
         *
         * @note The caller decides which events are passed while the window is inactive,
         *       but the deactivation event itself must be passed.
         * @note The root widget must remain valid for the duration of this call, event
         *       handlers must not destroy it or the parents of the widget being handled.
         *       The handlers must not throw.
         */
        bool process_input_event(widget* root, const input::event_args& e);

        /**
         * @brief Sets the widget that receives keyboard input.
         *
         * @param v widget to receive keyboard input, or nullptr to clear the focus.
         *
         * @details If the widget does not accept focus, or the widget or one of its parents is
         *          hidden or disabled, the focus is cleared. The previous widget receives
         *          on_focus_lost(), then the new one receives on_focus_gained().
         *
         * @note The next mouse press can move the focus again.
         */
        void set_keyboard_focus(widget* v);

        /**
         * @brief Removes the references to a widget and its descendants from the router.
         *
         * @param subtree Root of the subtree that is about to be removed, can be nullptr.
         *
         * @details Clears the hover, capture, keyboard focus and click tracking which refer
         *          to the subtree. No event handlers are called. The pressed buttons are
         *          kept, so no widget receives mouse events until they are released.
         *
         * @note Must be called before the subtree is removed or destroyed. Hiding or
         *       disabling a widget does not require this call.
         */
        void forget(const widget* subtree) noexcept;

        /**
         * @brief Returns last mouse position.
         */
        math::vec2 mouse_pos() const noexcept;

        /**
         * @brief Returns the hovered widget as of the last processed event.
         *
         * @return The hovered widget, which can be disabled, or nullptr. Only one widget is
         *         hovered, its parents are not. While a button is held, only the captured
         *         widget and its descendants can be hovered.
         */
        widget* hovered() const noexcept;

        /**
         * @brief Returns the widget currently holding the mouse capture.
         *
         * @return Captured widget, or nullptr. nullptr does not mean that no button is
         *         held: nobody could handle the press, or the widget could lose the capture.
         */
        widget* captured() const noexcept;

        /**
         * @brief Returns the widget currently receiving keyboard input.
         * @return Keyboard-focused widget, or nullptr if no widget has focus.
         */
        widget* keyboard_focus() const noexcept;

    private:
        /// @brief Handles a button press: moves the focus, bubbles the press, the handler captures the mouse.
        bool mouse_down(widget* root, const mouse_down_event_args& e);

        /// @brief Updates the hover and delivers the movement.
        bool mouse_move(widget* root, const mouse_move_event_args& e);

        /// @brief Delivers a button release and, after the last button, a click if it happened.
        bool mouse_up(widget* root, const mouse_up_event_args& e);

        /// @brief Updates the hover and delivers the wheel.
        bool mouse_wheel(widget* root, const mouse_wheel_event_args& e);

        /// @brief The system took the mouse away: cancels the whole press, no releases are expected.
        void mouse_capture_lost(const mouse_capture_lost_event_args& e);

        /// @brief Notifies the captured widget and releases it, the buttons stay pressed.
        void drop_capture(event_time_us timestamp);

        /// @brief Window deactivation: cancels the press, clears the hover, focus and modifiers.
        void deactivate(event_time_us timestamp);

        /// @brief Releases hidden or disabled views from capture and focus, hidden views from hover.
        void validate(event_time_us timestamp);

        /**
         * @brief Delivers a mouse event: to the captured widget while a button is held,
         *        otherwise bubbles it from the hovered widget.
         * @param f Callable `bool(widget*)`, returns true if the widget handled the event.
         */
        template<class F>
        bool deliver_mouse(F&& f);

        /// @brief Finds the widget to hover, while a button is held only the captured subtree is considered.
        void update_hover(widget* root, math::vec2 pos, event_time_us timestamp);

        /// @brief Changes the hovered widget: sends leave to the old one, then enter to the new one.
        void set_hovered(widget* v, math::vec2 pos, event_time_us timestamp);

        /// @brief Returns 2 for a double click, otherwise 1. The hover must be already updated.
        uint8 count_click(const mouse_down_event_args& e) const noexcept;

        /// @brief Updates the state of the modifiers, other keys are ignored.
        void track_modifier(keyboard_key key, bool down) noexcept;

        /// @brief Returns the currently held modifiers.
        key_modifiers modifiers() const noexcept;

        /// @brief Maps a key pressed with the given modifiers to a system command.
        /// @return The command, or command_type::none if the combination is not a command.
        static command_type map_command(keyboard_key key, key_modifiers m) noexcept;

        /// @brief Bubbles a command from the focused widget. Returns true if someone handled it.
        bool send_command(command_type cmd, event_time_us timestamp);

    private:
        /// @brief Tracks a mouse press that may become a click.
        struct press_t
        {
            widget*       target = nullptr;            // the widget under the cursor, not the capturing one
            mouse_button  button = mouse_button::none; // none: there is no press
            event_time_us timestamp{};
            math::vec2    pos;
            uint8         click_count = 0;
        };

        widget* m_hovered = nullptr;        ///< Deepest widget under the mouse cursor, its parents are hovered too.
        widget* m_captured = nullptr;       ///< widget currently holding mouse capture.
        widget* m_keyboard_focus = nullptr; ///< widget currently receiving keyboard input.

        press_t m_press;                    ///< Current press, reset when it can no longer become a click.
        press_t m_last_click;               ///< Previous click, used for double-click detection.

        uint32 m_pressed = 0;               ///< Bitmask of currently pressed mouse buttons.
        uint8  m_modifier_keys = 0;         ///< Bitmask of currently pressed modifier keys.
        bool   m_press_in_ui = false;

        math::vec2 m_mouse_pos;
    };

} // namespace tavros::ui
