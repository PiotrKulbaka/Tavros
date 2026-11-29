#include <tavros/ui/input/input_router.hpp>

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
        bool is_inside(view* v, const view* subtree) noexcept
        {
            return v && (v == subtree || v->is_child_of(subtree));
        }

        /// The topmost clickable view under the point
        view* find_view_in_pos(view* v, math::vec2 pos) noexcept
        {
            if (!v || !v->is_visible() || !v->hit_test(pos)) {
                return nullptr;
            }

            view* found = v->is_clickable() ? v : nullptr;
            for (view* child = v->first_child(); child; child = child->next()) {
                if (view* hit = find_view_in_pos(child, pos)) {
                    found = hit; // the next child is drawn above
                }
            }
            return found;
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
        }

    } // namespace

    void input_router::process_input_event(view* root, const input::event_args& e) noexcept
    {
        const auto timestamp = event_time_us(static_cast<event_time_us::rep>(e.time_us));

        // The previous event could hide or disable a view
        validate(timestamp);

        switch (e.type) {
        case input::event_type::mouse_enter:
            update_hover(root, e.vec, timestamp);
            break;

        case input::event_type::mouse_leave:
            // While a button is held the mouse is still captured by the window
            if (m_pressed == 0) {
                set_hovered(nullptr, math::vec2(), timestamp);
            }
            break;

        case input::event_type::mouse_down:
            mouse_down(root, mouse_down_event_args{.timestamp = timestamp, .button = to_ui_mouse_button(e.button), .modifiers = modifiers(), .pos = e.vec});
            break;

        case input::event_type::mouse_move:
            mouse_move(root, mouse_move_event_args{.timestamp = timestamp, .modifiers = modifiers(), .pos = e.vec});
            break;

        case input::event_type::mouse_move_delta:
            // There is no position, so the hover cannot change
            if (view* target = mouse_target()) {
                target->on_mouse_delta_move(mouse_delta_move_event_args{.timestamp = timestamp, .modifiers = modifiers(), .delta = e.vec});
            }
            break;

        case input::event_type::mouse_up:
            mouse_up(root, mouse_up_event_args{.timestamp = timestamp, .button = to_ui_mouse_button(e.button), .modifiers = modifiers(), .pos = e.vec});
            break;

        case input::event_type::mouse_wheel:
            mouse_wheel(root, mouse_wheel_event_args{.timestamp = timestamp, .modifiers = modifiers(), .wheel_delta = e.wheel, .pos = e.vec});
            break;

        case input::event_type::mouse_capture_lost:
            drop_capture(timestamp);
            break;

        case input::event_type::key_down:
            [[fallthrough]];
        case input::event_type::key_up: {
            const bool down = e.type == input::event_type::key_down;
            // Before the arguments: the event of the Shift key already has shift = true
            track_modifier(e.key, down);

            if (e.key != keyboard_key::none && m_keyboard_focus) {
                const keyboard_key_up_event_args a{.timestamp = timestamp, .modifiers = modifiers(), .key = e.key};
                if (down) {
                    m_keyboard_focus->on_key_down(a);
                } else {
                    m_keyboard_focus->on_key_up(a);
                }
            }
        } break;

        case input::event_type::key_press: {
            const key_press_event_args a{.timestamp = timestamp, .key_char = static_cast<uint32>(e.key_char)};
            // The repeats are unrolled here, so the views do not care about them.
            // The focus is checked every time: a handler can change it.
            for (int i = 0, count = std::max<int>(e.repeats, 1); i < count && m_keyboard_focus; ++i) {
                m_keyboard_focus->on_key_press(a);
            }
        } break;

        case input::event_type::deactivate:
            deactivate(timestamp);
            break;

        default:
            break;
        }
    }

    void input_router::set_keyboard_focus(view* v)
    {
        if (v && (!v->is_focusable() || !v->is_active())) {
            v = nullptr;
        }
        if (v == m_keyboard_focus) {
            return;
        }

        view* old = std::exchange(m_keyboard_focus, v);
        if (old) {
            old->on_focus_lost();
        }

        // The handler above could remove the view or move the focus further
        if (v && m_keyboard_focus == v) {
            v->on_focus_gained();
        }
    }

    void input_router::forget(const view* subtree) noexcept
    {
        if (!subtree) {
            return;
        }

        // No notifications: the views are being destroyed
        if (is_inside(m_hovered, subtree)) {
            m_hovered = nullptr;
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

    view* input_router::hovered() const noexcept
    {
        return m_hovered;
    }

    view* input_router::captured() const noexcept
    {
        return m_captured;
    }

    view* input_router::keyboard_focus() const noexcept
    {
        return m_keyboard_focus;
    }

    void input_router::mouse_down(view* root, const mouse_down_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);

        const bool first = m_pressed == 0;
        m_pressed |= button_bit(e.button);

        auto args = e;
        args.click_count = 1;

        if (first) {
            // The first button chooses the target
            m_captured = m_hovered && m_hovered->is_active() ? m_hovered : nullptr;
            args.click_count = count_click(e);
            m_press = {m_captured, e.button, e.timestamp, e.pos, args.click_count};

            // A press on empty space or on a non focusable view removes the focus
            set_keyboard_focus(m_captured);
        } else {
            // Another button cancels the click
            m_press = {};
            m_last_click = {};
        }

        // The focus handlers above could remove the view, then forget() has cleared the pointer
        if (m_captured) {
            m_captured->on_mouse_down(args);
        }
    }

    void input_router::mouse_move(view* root, const mouse_move_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);

        if (view* target = mouse_target()) {
            target->on_mouse_move(e);
        }
    }

    void input_router::mouse_up(view* root, const mouse_up_event_args& e)
    {
        // Before the delivery: the view must know whether the button is released over it
        update_hover(root, e.pos, e.timestamp);

        // The press was not seen: it happened outside the window or has been cancelled
        const auto bit = button_bit(e.button);
        if ((m_pressed & bit) == 0) {
            return;
        }
        m_pressed &= ~bit;

        auto args = e;
        args.click_count = e.button == m_press.button ? m_press.click_count : uint8(1);

        if (m_captured) {
            m_captured->on_mouse_up(args);
        }

        if (m_pressed != 0) {
            return;
        }

        // A click: the same button is pressed and released over the same view
        const bool clicked = e.button == m_press.button && m_captured && m_hovered == m_captured && m_captured->is_active();

        m_last_click = clicked ? m_press : press_t{};
        m_press = {};

        if (clicked) {
            m_captured->on_mouse_click(args); // can remove the view, then forget() clears m_captured
        }

        m_captured = nullptr;
        update_hover(root, e.pos, e.timestamp); // hover the view under the cursor
    }

    void input_router::mouse_wheel(view* root, const mouse_wheel_event_args& e)
    {
        update_hover(root, e.pos, e.timestamp);

        if (view* target = mouse_target()) {
            target->on_mouse_wheel(e);
        }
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
        if (view* v = std::exchange(m_captured, nullptr)) {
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
        // A disabled view stays hovered, it still blocks the views below
        if (m_hovered && !m_hovered->is_shown()) {
            set_hovered(nullptr, math::vec2(), timestamp);
        }
        if (m_keyboard_focus && !m_keyboard_focus->is_active()) {
            set_keyboard_focus(nullptr);
        }
    }

    view* input_router::mouse_target() const noexcept
    {
        // While a button is held only the captured view receives the events
        if (m_pressed != 0) {
            return m_captured;
        }
        return m_hovered && m_hovered->is_active() ? m_hovered : nullptr;
    }

    void input_router::update_hover(view* root, math::vec2 pos, event_time_us timestamp)
    {
        view* next = nullptr;

        if (m_pressed == 0) {
            next = find_view_in_pos(root, pos);
        } else if (m_captured && m_captured->hit_test(pos)) {
            next = m_captured; // other views are not highlighted during a drag
        }

        set_hovered(next, pos, timestamp);
    }

    void input_router::set_hovered(view* v, math::vec2 pos, event_time_us timestamp)
    {
        if (v == m_hovered) {
            return;
        }

        view* old = std::exchange(m_hovered, v);
        if (old) {
            old->on_mouse_leave({.timestamp = timestamp});
        }
        if (v && m_hovered == v) {
            v->on_mouse_enter({.timestamp = timestamp, .pos = pos});
        }
    }

    uint8 input_router::count_click(const mouse_down_event_args& e) const noexcept
    {
        const auto delta = e.pos - m_last_click.pos;

        // Only a single click can be followed by a double one, there are no triple clicks
        const bool second = m_last_click.click_count == 1
                         && m_last_click.target == m_captured
                         && m_last_click.button == e.button
                         && e.timestamp - m_last_click.timestamp <= k_double_click_time
                         && delta.x * delta.x + delta.y * delta.y <= k_double_click_radius * k_double_click_radius;

        return second ? uint8(2) : uint8(1);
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

} // namespace tavros::ui
