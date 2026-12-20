#pragma once

#include <tavros/input/event_args.hpp>
#include <chrono>

namespace tavros::ui
{

    enum class mouse_button : uint8
    {
        none = 0,
        primary,
        secondary,
        middle,
        x_button1,
        x_button2,
    };

    using keyboard_key = input::keyboard_key;

    using event_time_us = std::chrono::microseconds;

    struct key_modifiers
    {
        bool shift = false;
        bool ctrl = false;
        bool alt = false;
    };

    struct mouse_button_down_up_click_event_args
    {
        event_time_us timestamp{};
        mouse_button  button = mouse_button::none;
        key_modifiers modifiers;
        math::vec2    pos;
        uint8         click_count = 0;
    };

    using mouse_down_event_args = mouse_button_down_up_click_event_args;
    using mouse_up_event_args = mouse_button_down_up_click_event_args;
    using mouse_click_event_args = mouse_button_down_up_click_event_args;

    struct mouse_capture_lost_event_args
    {
        event_time_us timestamp{};
    };

    struct mouse_move_event_args
    {
        event_time_us timestamp{};
        key_modifiers modifiers;
        math::vec2    pos;
    };

    struct mouse_delta_move_event_args
    {
        event_time_us timestamp{};
        key_modifiers modifiers;
        math::vec2    delta;
    };

    struct mouse_wheel_event_args
    {
        event_time_us timestamp{};
        key_modifiers modifiers;
        math::vec2    wheel_delta;
        math::vec2    pos;
    };

    struct mouse_enter_event_args
    {
        event_time_us timestamp{};
        math::vec2    pos;
    };

    struct mouse_leave_event_args
    {
        event_time_us timestamp{};
    };

    struct keyboard_key_up_down_event_args
    {
        event_time_us timestamp{};
        key_modifiers modifiers;
        keyboard_key  key = keyboard_key::none;
    };

    using keyboard_key_down_event_args = keyboard_key_up_down_event_args;
    using keyboard_key_up_event_args = keyboard_key_up_down_event_args;

    struct key_press_event_args
    {
        event_time_us timestamp{};
        char32        key_char = 0; // unicode
    };

    enum class command_type : uint8
    {
        none = 0,
        copy,
        cut,
        paste,
        select_all,
        undo,
        redo,

        move_left,
        move_right,
        move_up,
        move_down,
        move_start,
        move_end,

        delete_backward,
        delete_forward,
    };

    struct command_event_args
    {
        event_time_us timestamp{};
        command_type  cmd = command_type::none;
        key_modifiers modifiers;
    };

} // namespace tavros::ui
