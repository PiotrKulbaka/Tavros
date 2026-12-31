#pragma once

#include <tavros/core/math.hpp>
#include <tavros/core/geometry.hpp>
#include <tavros/core/memory/memory.hpp>
#include <tavros/core/string_view.hpp>
#include <tavros/core/string.hpp>
#include <tavros/core/fixed_string.hpp>
#include <tavros/renderer/render_system.hpp>

#include <tavros/input/event_args.hpp>

namespace tavros::ui
{

    class widget;

    using thickness4 = geometry::thickness4;
    using radius4 = geometry::radius4;
    using aabb2 = geometry::aabb2;

    constexpr auto k_max_ui_size = std::numeric_limits<float>::max();

    enum class orientation_axis : uint8
    {
        horizontal,
        vertical,
    };

    enum class flow_order : uint8
    {
        forward,
        backward,
    };

    enum class content_flow : uint8
    {
        left_to_right,
        right_to_left,
        top_to_bottom,
        bottom_to_top,
    };

    enum class arrangement_strategy
    {
        start,
        center,
        end,
        space_between,
        space_around,
        space_evenly,
    };

    enum class content_mode : uint8
    {
        fit,
        fill,
    };

    enum class alignment : uint8
    {
        start,
        center,
        end,
        stretch,
    };

    enum class widget_capability : uint8
    {
        pointer,
        wheel,
        focus,
        command
    };


    struct layout_constraints
    {
        math::vec2 min_size;
        math::vec2 max_size;
    };


    enum struct icon_kind
    {
        none,
        check,
        dash,
        dot,
        close,
        plus,
        minus,
        arrow_up,
        arrow_down,
        arrow_left,
        arrow_right,
    };


    using text_align = renderer::text_align;

    using text_archetype = renderer::text_archetype;
    using text_lines_archetype = renderer::text_lines_archetype;

    enum class surface_role
    {
        /// An interactive surface with its own look: button, tab, the box of a checkbox,
        control,

        /// A passive background that groups other widgets: panel, card, window body.
        container,

        /// A place for input or a track that is being filled: text input, spin box.
        field,

        /// The filled part: progress bar. No edge and no focus indicator, (inside a field).
        fill,

        /// Lies above everything else: popup, dropdown, context menu, tooltip, dialog.
        overlay,

        /// A background that doesn't draw attention to itself: checkbox or a radio button.
        item,
    };

    enum class accent_type : uint8
    {
        inherit,
        primary,
        secondary,
        ghost,
    };

    enum class semantic_type : uint8
    {
        inherit,
        neutral,
        success,
        warning,
        danger,
    };

    enum class visual_state_flags : uint32
    {
        none = 0,

        // keyboard focus
        focused = 1 << 0,

        // Item selected
        selected = 1 << 1,

        // Mouse state
        hovered = 1 << 2,
        pressed = 1 << 3,
        disabled = 1 << 4,

        // By accent
        primary = 1 << 5,
        secondary = 1 << 6,
        ghost = 1 << 7,

        // By semantic
        neutral = 1 << 8,
        success = 1 << 9,
        warning = 1 << 10,
        danger = 1 << 11,

        // By role
        control = 1 << 12,
        container = 1 << 13,
        field = 1 << 14,
        fill = 1 << 15,
        overlay = 1 << 16,
        item = 1 << 17,

        // By shape
        round_background = 1 << 18,
        no_border = 1 << 19,
        no_background = 1 << 20,

        // Only debug flags
        debug_draw = 1 << 21,
        debug_hovered = 1 << 22,
        debug_show_info = 1 << 23,
        debug_no_shadow = 1 << 24,
    };

    using visual_state = core::flags<visual_state_flags>;

    constexpr visual_state operator|(visual_state_flags lhs, visual_state_flags rhs) noexcept
    {
        return visual_state(lhs) | visual_state(rhs);
    }

    constexpr visual_state operator~(visual_state_flags v) noexcept
    {
        return ~visual_state(v);
    }

    constexpr visual_state_flags surface_role_to_visual_state_flag(surface_role r) noexcept
    {
        switch (r) {
        case surface_role::control:
            return visual_state_flags::control;
        case surface_role::container:
            return visual_state_flags::container;
        case surface_role::field:
            return visual_state_flags::field;
        case surface_role::fill:
            return visual_state_flags::fill;
        case surface_role::overlay:
            return visual_state_flags::overlay;
        case surface_role::item:
            return visual_state_flags::item;
        }
        TAV_UNREACHABLE();
    }

    inline constexpr auto k_accent_mask = visual_state_flags::primary | visual_state_flags::secondary | visual_state_flags::ghost;
    inline constexpr auto k_semantic_mask = visual_state_flags::neutral | visual_state_flags::success | visual_state_flags::warning | visual_state_flags::danger;
    inline constexpr auto k_role_mask = visual_state_flags::control | visual_state_flags::container | visual_state_flags::field | visual_state_flags::fill | visual_state_flags::overlay | visual_state_flags::item;
    inline constexpr auto k_debug_mask = visual_state_flags::debug_draw | visual_state_flags::debug_hovered | visual_state_flags::debug_show_info;


    // Colors of the debug overlay
    constexpr math::color32 k_debug_content_box_color(0x80FFC97F);
    constexpr math::color32 k_debug_padding_box_color(0x80C5FF7F);
    constexpr math::color32 k_debug_border_box_color(0x80ED7FFF);
    constexpr math::color32 k_debug_margin_box_color(0x807FE9FF);
    constexpr math::color32 k_debug_hit_box_color(0xFF8EFF7F);
    constexpr math::color32 k_debug_outside_hit_box_color(0xFF8E7FFF);
    constexpr float         k_debug_hit_box_line_thickness = 2.0f;


    constexpr math::color32 k_placeholder_color(0xFF8A8A93);
    constexpr auto          k_labled_icon_default_spacing = 8.0f;
    constexpr auto          k_widgets_default_font_size = 8.0f;
    constexpr auto          k_widgets_default_padding = thickness4(4.0f);
    constexpr auto          k_widgets_default_margin = thickness4(2.0f);
    constexpr auto          k_separator_default_thickness = 2.0f;
    constexpr auto          k_separator_default_spacing = 4.0f;
    constexpr auto          k_progress_bar_default_thickness = 8.0f;
    constexpr auto          k_scroll_bar_default_thickness = 6.0f;

    constexpr auto k_icon_view_default_size = 16.0f;
    constexpr auto k_radio_button_default_mark_gap = 16.0f;


} // namespace tavros::ui
