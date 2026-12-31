#include <tavros/ui/input/input_router.hpp>

#include <tavros/ui/tree_walker.hpp>

#include <algorithm>
#include <utility>

namespace tavros::ui
{

    namespace
    {
        constexpr event_time_us k_double_click_time{500'000};
        constexpr float         k_double_click_radius = 4.0f; // px

        // Bits of m_modifier_keys: left and right keys are tracked separately
        constexpr uint8 k_shift_keys = 0x03;
        constexpr uint8 k_ctrl_keys = 0x0c;
        constexpr uint8 k_alt_keys = 0x30;

        uint32 button_bit(mouse_button button) noexcept
        {
            return 1u << static_cast<uint32>(button);
        }

        /// The subtree root itself or any of its descendants
        bool is_inside(const widget* v, const widget* subtree) noexcept
        {
            return v && (v == subtree || v->is_child_of(subtree));
        }

        /**
         * The topmost visible widget under the point that satisfies the predicate, in the same
         * order as drawing. Other widgets are transparent for the mouse, an overlay never is.
         * The whole tree is checked: an overlay can be outside of the bounds of its parent.
         * If `subtree` is set, only its widgets (and their overlays) are taken.
         */
        template<class Pred>
        widget* find_in_pos(widget* root, math::vec2 pos, const Pred& accepts, const widget* subtree = nullptr) noexcept
        {
            if (!root) {
                return nullptr;
            }

            struct no_state
            {
            };

            // The children are clipped by the content box
            const auto children_area = [](const widget& w) {
                return w.content_box();
            };

            widget* found = nullptr;
            uint32  found_layer = 0;

            tree_walker<no_state> walker;
            walker.walk(*root, {}, children_area, [&](widget& v, no_state s, const geometry::aabb2& clip, uint32 layer) {
                // Later in the order means above, but only inside the same or a higher layer
                if (layer >= found_layer && clip.contains_point(pos) && v.hit_test(pos)
                    && (!subtree || is_inside(&v, subtree)) && (v.is_overlay() || accepts(v))) {
                    found = &v;
                    found_layer = layer;
                }
                return s;
            });

            return found;
        }

        /// The topmost widget under the point that accepts the pointer
        widget* find_view_in_pos(widget* root, math::vec2 pos, const widget* subtree = nullptr) noexcept
        {
            const auto accepts = [](const widget& w) {
                return w.supports(widget_capability::pointer);
            };
            return find_in_pos(root, pos, accepts, subtree);
        }

        /// The nearest focusable widget: the widget itself or one of its parents
        widget* find_focusable(widget* v) noexcept
        {
            for (; v; v = v->parent()) {
                if (v->supports(widget_capability::focus)) {
                    return v;
                }
            }
            return nullptr;
        }

        /**
         * Offers the event from the target up to the root until a handler returns true.
         *
         * If the target is not active (it or a parent is disabled or hidden), the event is
         * swallowed: a disabled widget blocks the views below it and does not pass the event up.
         * A parent is taken before the call: the handler can remove the widget itself.
         *
         * Returns the widget that handled the event, or nullptr.
         */
        template<class F>
        widget* bubble(widget* target, F&& deliver)
        {
            if (!target || !target->is_active()) {
                return nullptr;
            }

            for (widget* v = target; v;) {
                widget* up = v->parent();
                if (deliver(v)) {
                    return v;
                }
                v = up;
            }
            return nullptr;
        }

        /// The next receiver of a pointer event. An overlay is a separate surface: the pointer
        /// events do not go through it to the parent (the keys and the commands do)
        widget* pointer_parent(widget* v) noexcept
        {
            return v->is_overlay() ? nullptr : v->parent();
        }

        /// The same as bubble(), for the pointer events
        template<class F>
        widget* bubble_pointer(widget* target, F&& deliver)
        {
            if (!target || !target->is_active()) {
                return nullptr;
            }

            for (widget* v = target; v;) {
                widget* up = pointer_parent(v);
                if (deliver(v)) {
                    return v;
                }
                v = up;
            }
            return nullptr;
        }

        mouse_button to_ui_mouse_button(input::mouse_button button) noexcept
        {
            switch (button) {
            case input::mouse_button::none:
                return mouse_button::none;

            case input::mouse_button::left:
                return mouse_button::primary;

            case input::mouse_button::right:
                return mouse_button::secondary;

            case input::mouse_button::middle:
                return mouse_button::middle;

            case input::mouse_button::x_button1:
                return mouse_button::x_button1;

            case input::mouse_button::x_button2:
                return mouse_button::x_button2;

            case input::mouse_button::last_button:
                return mouse_button::none;
            }
            return mouse_button::none;
        }
    } // namespace

    template<class F>
    bool input_router::deliver_mouse(F&& f)
    {
        // While a button is held only the captured widget receives the events
        if (m_pressed != 0) {
            return m_captured && f(m_captured);
        }
        return bubble_pointer(m_hovered, f) != nullptr;
    }

    bool input_router::process_input_event(widget* root, const input::event_args& e)
    {
        const auto timestamp = event_time_us(static_cast<event_time_us::rep>(e.time_us));

        // The previous event could hide or disable a widget
        validate(timestamp);

        switch (e.type) {
        case input::event_type::mouse_enter:
            m_mouse_pos = e.vec;
            update_hover(root, e.vec, timestamp);
            break;

        case input::event_type::mouse_leave:
            m_mouse_pos = e.vec;
            // While a button is held the mouse is still captured by the window
            if (m_pressed == 0) {
                set_hovered(nullptr, math::vec2(), timestamp);
            }
            break;

        case input::event_type::mouse_down:
            m_mouse_pos = e.vec;
            return mouse_down(root, mouse_down_event_args{.timestamp = timestamp, .button = to_ui_mouse_button(e.button), .modifiers = modifiers(), .pos = e.vec});

        case input::event_type::mouse_move:
            m_mouse_pos = e.vec;
            return mouse_move(root, mouse_move_event_args{.timestamp = timestamp, .modifiers = modifiers(), .pos = e.vec});

        case input::event_type::mouse_move_delta: {
            // There is no position, so the hover cannot change
            const mouse_delta_move_event_args a{.timestamp = timestamp, .modifiers = modifiers(), .delta = e.vec};
            const bool                        handled = deliver_mouse([&](widget* v) { return v->on_mouse_delta_move(a); });
            return handled || (m_pressed != 0 && m_press_in_ui);
        }

        case input::event_type::mouse_up:
            m_mouse_pos = e.vec;
            return mouse_up(root, mouse_up_event_args{.timestamp = timestamp, .button = to_ui_mouse_button(e.button), .modifiers = modifiers(), .pos = e.vec});

        case input::event_type::mouse_wheel:
            m_mouse_pos = e.vec;
            return mouse_wheel(root, mouse_wheel_event_args{.timestamp = timestamp, .modifiers = modifiers(), .wheel_delta = e.wheel, .pos = e.vec});

        case input::event_type::mouse_capture_lost:
            mouse_capture_lost({.timestamp = timestamp});
            break;

        case input::event_type::key_down:
            [[fallthrough]];
        case input::event_type::key_up: {
            const bool down = e.type == input::event_type::key_down;
            // Before the arguments: the event of the Shift key already has shift = true
            track_modifier(e.key, down);

            if (e.key == keyboard_key::none) {
                break;
            }

            // Commands go first
            bool handled = false;
            if (down) {
                if (const auto cmd = map_command(e.key, modifiers()); cmd != command_type::none) {
                    handled = send_command(cmd, timestamp);
                }
            }

            const keyboard_key_up_event_args a{.timestamp = timestamp, .modifiers = modifiers(), .key = e.key};
            // The key is delivered even if the command is handled
            if (bubble(m_keyboard_focus, [&](widget* v) { return down ? v->on_key_down(a) : v->on_key_up(a); })) {
                handled = true;
            }
            return handled;
        }

        case input::event_type::key_press: {
            const key_press_event_args a{.timestamp = timestamp, .key_char = e.key_char};
            // The repeats are unrolled here, so the views do not care about them.
            // The focus is checked every time: a handler can change it.
            bool handled = false;
            for (int i = 0, count = std::max<int>(e.repeats, 1); i < count && m_keyboard_focus; ++i) {
                if (bubble(m_keyboard_focus, [&](widget* v) { return v->on_key_press(a); })) {
                    handled = true;
                }
            }
            return handled;
        }

        case input::event_type::deactivate:
            deactivate(timestamp);
            break;

        default:
            break;
        }

        // Window notifications and unknown events are never consumed by the UI
        return false;
    }

    void input_router::set_keyboard_focus(widget* v)
    {
        if (v && (!v->supports(widget_capability::focus) || !v->is_active())) {
            v = nullptr;
        }
        if (v == m_keyboard_focus) {
            return;
        }

        widget* old = std::exchange(m_keyboard_focus, v);
        if (old) {
            old->on_focus_lost();
        }

        // The handler above could remove the widget or move the focus further
        if (v && m_keyboard_focus == v) {
            v->on_focus_gained();
        }
    }

    void input_router::forget(const widget* subtree) noexcept
    {
        if (!subtree) {
            return;
        }

        // No notifications: the views are being destroyed
        if (is_inside(m_hovered, subtree)) {
            m_hovered = nullptr; // the next update_hover finds the new one
        }
        if (is_inside(m_captured, subtree)) {
            m_captured = nullptr;
        }
        if (is_inside(m_keyboard_focus, subtree)) {
            m_keyboard_focus = nullptr;
        }
        if (is_inside(m_press.target, subtree)) {
            m_press = {};
        }
        if (is_inside(m_last_click.target, subtree)) {
            m_last_click = {};
        }
    }

    math::vec2 input_router::mouse_pos() const noexcept
    {
        return m_mouse_pos;
    }

    widget* input_router::hovered() const noexcept
    {
        return m_hovered;
    }

    widget* input_router::captured() const noexcept
    {
        return m_captured;
    }

    widget* input_router::keyboard_focus() const noexcept
    {
        return m_keyboard_focus;
    }

    bool input_router::mouse_down(widget* root, const mouse_down_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);

        const bool first = m_pressed == 0;
        m_pressed |= button_bit(e.button);

        auto args = e;
        args.click_count = 1;

        if (!first) {
            // Another button cancels the click, only the captured widget is notified
            m_press = {};
            m_last_click = {};
            if (m_captured) {
                m_captured->on_mouse_down(args);
            }
            return m_press_in_ui;
        }

        // Decided once, before the handlers: they can remove the widget.
        // The whole press, up to the last release, belongs to the UI or to the application.
        m_press_in_ui = m_hovered != nullptr;

        // The first button starts the press. The target is the widget under the cursor,
        // the capturing widget is the one that handles the press and can be its parent.
        args.click_count = count_click(e);
        if (args.click_count < 3) {
            ++m_last_click.click_count;
            m_last_click.timestamp = e.timestamp;
        }

        m_captured = nullptr;
        m_press = {m_hovered, e.button, e.timestamp, e.pos, args.click_count};

        // A press on empty space or on a widget without a focusable parent removes the focus
        set_keyboard_focus(m_hovered && m_hovered->is_active() ? find_focusable(m_hovered) : nullptr);

        // The focus handlers above could remove the widget: then forget() has cleared m_press
        widget* target = m_press.target;
        if (!target || !target->is_active()) {
            return m_press_in_ui;
        }

        // The first widget that handles the press captures the mouse.
        // m_captured is set before the call: if the handler removes the widget, forget() clears it.
        for (widget* v = target; v;) {
            widget* up = pointer_parent(v);
            m_captured = v;
            if (v->on_mouse_down(args)) {
                break;
            }
            m_captured = nullptr;
            v = up;
        }

        return m_press_in_ui;
    }

    bool input_router::mouse_move(widget* root, const mouse_move_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);
        const bool handled = deliver_mouse([&](widget* v) { return v->on_mouse_move(e); });

        if (m_pressed != 0) {
            return m_press_in_ui;
        }
        return handled || m_hovered != nullptr;
    }

    bool input_router::mouse_up(widget* root, const mouse_up_event_args& e)
    {
        // Before the delivery: the widget must know whether the button is released over it
        update_hover(root, e.pos, e.timestamp);

        // The press was not seen: it happened outside the window or has been cancelled
        const auto bit = button_bit(e.button);
        if ((m_pressed & bit) == 0) {
            return false;
        }
        m_pressed &= ~bit;

        auto args = e;
        args.click_count = e.button == m_press.button ? m_press.click_count : uint8(1);

        // The release goes directly to the captured widget, without bubbling
        if (m_captured) {
            m_captured->on_mouse_up(args);
        }

        if (m_pressed != 0) {
            return m_press_in_ui;
        }

        // A click: the same button is pressed and released over the captured widget or its child
        const bool clicked = e.button == m_press.button
                          && m_captured
                          && is_inside(m_hovered, m_captured)
                          && m_captured->is_active();

        m_last_click = clicked ? m_press : press_t{};
        m_press = {};

        if (clicked) {
            m_captured->on_mouse_click(args); // can remove the widget, then forget() clears m_captured
        }

        m_captured = nullptr;
        update_hover(root, e.pos, e.timestamp); // hover the widget under the cursor

        return m_press_in_ui;
    }

    bool input_router::mouse_wheel(widget* root, const mouse_wheel_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);

        const auto deliver = [&](widget* v) { return v->on_mouse_wheel(e); };

        if (m_pressed != 0) {
            deliver_mouse(deliver);
            return m_press_in_ui;
        }

        // A widget with the pointer is taken too: a popup must not pass the wheel through itself
        widget* target = find_in_pos(root, e.pos, [](const widget& w) {
            return w.supports(widget_capability::pointer) || w.supports(widget_capability::wheel);
        });
        bubble_pointer(target, deliver);

        // The UI under the cursor consumes the wheel, even at the end of the scroll
        return target != nullptr;
    }

    void input_router::mouse_capture_lost(const mouse_capture_lost_event_args& e)
    {
        // There is nothing to cancel without a held button
        if (m_pressed == 0) {
            return;
        }

        m_pressed = 0;
        m_press = {};
        m_last_click = {};
        drop_capture(e.timestamp);
        set_hovered(nullptr, math::vec2(), e.timestamp);
    }

    void input_router::drop_capture(event_time_us timestamp)
    {
        if (widget* v = std::exchange(m_captured, nullptr)) {
            v->on_mouse_capture_lost({.timestamp = timestamp});
        }
    }

    void input_router::deactivate(event_time_us timestamp)
    {
        m_modifier_keys = 0; // the releases will not come to an inactive window

        mouse_capture_lost({.timestamp = timestamp});
        set_hovered(nullptr, math::vec2(), timestamp);
        set_keyboard_focus(nullptr);
    }

    void input_router::validate(event_time_us timestamp)
    {
        // m_pressed is kept: until the release nobody else receives the events
        if (m_captured && !m_captured->is_active()) {
            drop_capture(timestamp);
        }
        // A disabled widget stays hovered, it still blocks the views below
        if (m_hovered && !m_hovered->is_shown()) {
            set_hovered(nullptr, math::vec2(), timestamp);
        }
        if (m_keyboard_focus && !m_keyboard_focus->is_active()) {
            set_keyboard_focus(nullptr);
        }
    }

    void input_router::update_hover(widget* root, math::vec2 pos, event_time_us timestamp)
    {
        widget* next = nullptr;

        if (m_pressed == 0) {
            next = find_view_in_pos(root, pos);
        } else if (m_captured) {
            // During a drag only the captured subtree is highlighted
            next = find_view_in_pos(root, pos, m_captured);

            // The captured widget can handle the press without accepting the pointer itself
            if (!next && m_captured->is_visible() && m_captured->hit_test(pos)) {
                next = m_captured;
            }
        }

        set_hovered(next, pos, timestamp);
    }

    void input_router::set_hovered(widget* v, math::vec2 pos, event_time_us timestamp)
    {
        if (v == m_hovered) {
            return;
        }

        widget* old = std::exchange(m_hovered, v);
        if (old) {
            old->on_mouse_leave({.timestamp = timestamp});
        }

        // The handler above could remove the widget or move the hover further
        if (v && m_hovered == v) {
            v->on_mouse_enter({.timestamp = timestamp, .pos = pos});
        }
    }

    uint8 input_router::count_click(const mouse_down_event_args& e) const noexcept
    {
        const auto delta = e.pos - m_last_click.pos;
        const auto within_radius = delta.x * delta.x + delta.y * delta.y <= k_double_click_radius * k_double_click_radius;

        const bool same_click = m_last_click.target == m_hovered
                             && m_last_click.button == e.button
                             && e.timestamp - m_last_click.timestamp <= k_double_click_time
                             && within_radius;

        // A click sequence can contain at most three clicks.
        if (same_click && m_last_click.click_count < 3) {
            return m_last_click.click_count + 1;
        }

        return 1;
    }

    void input_router::track_modifier(keyboard_key key, bool down) noexcept
    {
        uint8 bit = 0;

        switch (key) {
        case keyboard_key::k_lshift:
            bit = 0x01;
            break;
        case keyboard_key::k_rshift:
            bit = 0x02;
            break;
        case keyboard_key::k_lcontrol:
            bit = 0x04;
            break;
        case keyboard_key::k_rcontrol:
            bit = 0x08;
            break;
        case keyboard_key::k_lalt:
            bit = 0x10;
            break;
        case keyboard_key::k_ralt:
            bit = 0x20;
            break;
        default:
            return;
        }

        m_modifier_keys = static_cast<uint8>(down ? m_modifier_keys | bit : m_modifier_keys & ~bit);
    }

    key_modifiers input_router::modifiers() const noexcept
    {
        key_modifiers m;
        m.shift = (m_modifier_keys & k_shift_keys) != 0;
        m.ctrl = (m_modifier_keys & k_ctrl_keys) != 0;
        m.alt = (m_modifier_keys & k_alt_keys) != 0;
        return m;
    }

    command_type input_router::map_command(keyboard_key key, key_modifiers m) noexcept
    {
        // Alt is not part of any text command. AltGr comes as Ctrl+Alt: it types characters
        if (m.alt) {
            return command_type::none;
        }

        // Movement and deletion: Shift and Ctrl are passed to the widget as modifiers
        switch (key) {
        case keyboard_key::k_left:
            return command_type::move_left;
        case keyboard_key::k_right:
            return command_type::move_right;
        case keyboard_key::k_up:
            return command_type::move_up;
        case keyboard_key::k_down:
            return command_type::move_down;
        case keyboard_key::k_home:
            return command_type::move_start;
        case keyboard_key::k_end:
            return command_type::move_end;
        case keyboard_key::k_backspace:
            return command_type::delete_backward;
        case keyboard_key::k_delete:
            return command_type::delete_forward;
        default:
            break;
        }

        // The rest are Ctrl shortcuts
        if (!m.ctrl) {
            return command_type::none;
        }

        // Shift only changes Z: Ctrl+Shift+Z is redo
        switch (key) {
        case keyboard_key::k_Z:
            return m.shift ? command_type::redo : command_type::undo;
        case keyboard_key::k_Y:
            return m.shift ? command_type::none : command_type::redo;
        default:
            break;
        }

        if (m.shift) {
            return command_type::none;
        }

        switch (key) {
        case keyboard_key::k_C:
            return command_type::copy;
        case keyboard_key::k_X:
            return command_type::cut;
        case keyboard_key::k_V:
            return command_type::paste;
        case keyboard_key::k_A:
            return command_type::select_all;
        default:
            return command_type::none;
        }
    }

    bool input_router::send_command(command_type cmd, event_time_us timestamp)
    {
        const command_event_args a{.timestamp = timestamp, .cmd = cmd, .modifiers = modifiers()};
        return bubble(m_keyboard_focus, [&](widget* v) {
                   return v->supports(widget_capability::command) && v->on_command(a);
               })
            != nullptr;
    }

} // namespace tavros::ui
