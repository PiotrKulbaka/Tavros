#pragma once

#include <tavros/ui/input/events.hpp>
#include <tavros/ui/view.hpp>

namespace tavros::ui
{

    /**
     * @brief Routes input events to the appropriate views.
     *
     * @details
     * Maintains the input interaction state for a view hierarchy and determines
     * which view receives each input event.
     *
     * Event routing rules:
     * - Mouse events are normally delivered to the view under the cursor.
     * - While a mouse button is held, mouse events are delivered to the captured view.
     * - Keyboard events are delivered to the view with keyboard focus.
     * - Modifier key states are tracked and included in mouse event processing.
     *
     * The router also tracks hover state, mouse capture, keyboard focus and
     * click sequences, including double-click detection.
     *
     * @note The router does not own any views. All stored view pointers are
     *       non-owning and must remain valid while referenced by the router.
     */
    class input_router : core::nonmovable, core::noncopyable
    {
    public:
        input_router() noexcept = default;
        ~input_router() noexcept = default;

        /**
         * @brief Processes an input event and routes it to the appropriate view.
         *
         * @param root Root of the view hierarchy used for hit testing and routing.
         * @param e Input event to process.
         *
         * @note The root view must remain valid for the duration of this call.
         */
        void process_input_event(view* root, const input::event_args& e) noexcept;

        /**
         * @brief Sets the view that receives keyboard input.
         *
         * @param v View to receive keyboard input, or nullptr to clear keyboard focus.
         *
         * @details Changing keyboard focus updates the router's focus state.
         *          Passing nullptr removes the current keyboard focus.
         */
        void set_keyboard_focus(view* v);

        /**
         * @brief Removes references to a view and its descendants from the router.
         *
         * @param subtree Root of the subtree that is about to be removed.
         *
         * @details Clears any hover, capture, keyboard focus or click-tracking
         *          state that references the specified subtree.
         *
         * @note Must be called before removing or destroying the subtree to
         *       prevent the router from retaining dangling pointers.
         */
        void forget(const view* subtree) noexcept;

        /**
         * @brief Returns the view currently under the mouse cursor.
         * @return Hovered view, or nullptr if no view is hovered.
         */
        view* hovered() const noexcept;

        /**
         * @brief Returns the view currently holding mouse capture.
         * @return Captured view, or nullptr if mouse capture is inactive.
         */
        view* captured() const noexcept;

        /**
         * @brief Returns the view currently receiving keyboard input.
         * @return Keyboard-focused view, or nullptr if no view has focus.
         */
        view* keyboard_focus() const noexcept;

    private:
        /// @brief Handles a mouse button press.
        void mouse_down(view* root, const mouse_down_event_args& e);

        /// @brief Handles mouse movement.
        void mouse_move(view* root, const mouse_move_event_args& e);

        /// @brief Handles a mouse button release.
        void mouse_up(view* root, const mouse_up_event_args& e);

        /// @brief Handles mouse wheel input.
        void mouse_wheel(view* root, const mouse_wheel_event_args& e);

        /// @brief Handles system-level mouse capture loss.
        void mouse_capture_lost(const mouse_capture_lost_event_args& e);

        /// @brief Drops mouse capture while preserving the pressed button state.
        void drop_capture(event_time_us timestamp);

        /// @brief Handles application or window deactivation.
        void deactivate(event_time_us timestamp);

        /// @brief Validates the current interaction state.
        void validate(event_time_us timestamp);

        /// @brief Returns the current mouse event target.
        view* mouse_target() const noexcept;

        /// @brief Updates the hovered view using hit testing.
        void update_hover(view* root, math::vec2 pos, event_time_us timestamp);

        /// @brief Changes the currently hovered view.
        void set_hovered(view* v, math::vec2 pos, event_time_us timestamp);

        /// @brief Determines the click count for a mouse press.
        uint8 count_click(const mouse_down_event_args& e) const noexcept;

        /// @brief Updates the tracked modifier key state.
        void track_modifier(keyboard_key key, bool down) noexcept;

        /// @brief Returns the currently active modifier keys.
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
