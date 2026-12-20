#pragma once

#include <tavros/core/math.hpp>
#include <tavros/core/geometry.hpp>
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

    enum class content_orient : uint8
    {
        horizontal,
        vertical,
    };

    enum class content_mode : uint8
    {
        fit,
        fill,
    };

    enum class h_alignment : uint8
    {
        left,
        center,
        right,
        stretch,
    };

    enum class v_alignment : uint8
    {
        top,
        center,
        bottom,
        stretch,
    };

    enum class widget_capability : uint8
    {
        pointer,
        focus,
        command
    };


    struct layout_constraints
    {
        math::vec2 min_size;
        math::vec2 max_size;
    };


    using text_align = renderer::text_align;

    enum class visual_state : uint32
    {
        none = 0,

        hovered = 1 << 0,
        pressed = 1 << 1,
        focused = 1 << 2,
        disabled = 1 << 3,
        active = 1 << 4,
        selected = 1 << 5,

        debug_draw = 1 << 6,
        debug_hovered = 1 << 7,
        debug_show_info = 1 << 8,

    };

    constexpr core::flags<visual_state> operator|(visual_state lhs, visual_state rhs) noexcept
    {
        return core::flags<visual_state>(lhs) | core::flags<visual_state>(rhs);
    }

    constexpr core::flags<visual_state> operator~(visual_state v) noexcept
    {
        return ~core::flags<visual_state>(v);
    }

    struct state_colors_t
    {
        math::color32 normal;
        math::color32 hovered;
        math::color32 pressed;
        math::color32 disabled;

        math::color32 get(core::flags<visual_state> state) const noexcept
        {
            if (state.has_flag(visual_state::disabled)) {
                return disabled;
            }
            if (state.has_flag(visual_state::pressed)) {
                return pressed;
            }
            if (state.has_flag(visual_state::hovered)) {
                return hovered;
            }
            return normal;
        }
    };

    // Colors of the debug overlay
    constexpr math::color32 k_debug_content_box_color(0x40FFC97F);
    constexpr math::color32 k_debug_padding_box_color(0x40C5FF7F);
    constexpr math::color32 k_debug_border_box_color(0x40ED7FFF);
    constexpr math::color32 k_debug_margin_box_color(0x407FE9FF);
    constexpr math::color32 k_debug_hit_box_color(0xFF8EFF7F);
    constexpr math::color32 k_debug_outside_hit_box_color(0xFF8E7FFF);
    constexpr float         k_debug_hit_box_line_thickness = 1.0f;

    // ---- Palette (cool, bluish-graphite; accent #1f7ae0) ----

    // Button
    constexpr auto k_button_default_font_size = 10.0f;
    constexpr auto k_button_default_border_thickness = thickness4(1.0f);
    constexpr auto k_button_default_border_radius = radius4(4.0f);
    constexpr auto k_button_default_padding = thickness4(13.0f, 4.0f);
    constexpr auto k_button_default_margin = thickness4(4.0f);
    constexpr auto k_button_default_background_colors = state_colors_t{math::make_color32("#2b3340"), math::make_color32("#3a4556"), math::make_color32("#1f7ae0"), math::make_color32("#252b35")};
    constexpr auto k_button_default_border_colors = state_colors_t{math::make_color32("#3a4454"), math::make_color32("#56657c"), math::make_color32("#4a9bf0"), math::make_color32("#2c333f")};
    constexpr auto k_button_default_text_colors = state_colors_t{math::make_color32("#c5d0e0"), math::make_color32("#ffffff"), math::make_color32("#ffffff"), math::make_color32("#6b7788")};

    // Mark indicator (checkbox / radio)
    constexpr auto k_mark_indicator_default_size = 14.0f;
    constexpr auto k_mark_indicator_default_border_thickness = thickness4(1.5f);
    constexpr auto k_mark_indicator_unchecked_default_background_colors = state_colors_t{math::make_color32("#1c222b"), math::make_color32("#252c38"), math::make_color32("#2f3846"), math::make_color32("#232933")};
    constexpr auto k_mark_indicator_unchecked_default_border_colors = state_colors_t{math::make_color32("#4a566a"), math::make_color32("#6f819c"), math::make_color32("#4a9bf0"), math::make_color32("#2c333f")};
    constexpr auto k_mark_indicator_unchecked_default_mark_colors = state_colors_t{math::make_color32("#c5d0e0"), math::make_color32("#ffffff"), math::make_color32("#ffffff"), math::make_color32("#6b7788")};
    constexpr auto k_mark_indicator_checked_default_background_colors = state_colors_t{math::make_color32("#1f7ae0"), math::make_color32("#3b90f0"), math::make_color32("#1767bd"), math::make_color32("#2a3a52")};
    constexpr auto k_mark_indicator_checked_default_border_colors = state_colors_t{math::make_color32("#4a9bf0"), math::make_color32("#6cb0f8"), math::make_color32("#135aa6"), math::make_color32("#2c333f")};
    constexpr auto k_mark_indicator_checked_default_mark_colors = state_colors_t{math::make_color32("#ffffff"), math::make_color32("#ffffff"), math::make_color32("#ffffff"), math::make_color32("#6b7788")};

    // Checkbox
    constexpr auto k_checkbox_default_font_size = 10.0f;
    constexpr auto k_checkbox_default_mark_gap = 8.0f;
    constexpr auto k_checkbox_default_padding = thickness4(2.0f);
    constexpr auto k_checkbox_default_text_colors = state_colors_t{math::make_color32("#c5d0e0"), math::make_color32("#ffffff"), math::make_color32("#e6eefa"), math::make_color32("#6b7788")};

    // Radio button
    constexpr auto k_radio_button_default_font_size = 10.0f;
    constexpr auto k_radio_button_default_mark_gap = 8.0f;
    constexpr auto k_radio_button_default_padding = thickness4(2.0f);
    constexpr auto k_radio_button_default_text_colors = state_colors_t{math::make_color32("#c5d0e0"), math::make_color32("#ffffff"), math::make_color32("#e6eefa"), math::make_color32("#6b7788")};

    // Separator
    constexpr auto k_separator_default_thickness = 1.0f;
    constexpr auto k_separator_default_spacing = 3.0f;
    constexpr auto k_separator_default_color = math::make_color32("#3a4454");

    constexpr auto k_label_edit_default_selection_color = math::make_color32("#2a78d6");

    struct selection_style_t
    {
        math::color32 color;
        radius4       radius;
    };

    // Text input
    constexpr auto k_text_input_default_font_size = 10.0f;
    constexpr auto k_text_input_default_width = 100.0f;
    constexpr auto k_text_input_default_border_thickness = thickness4(1.0f);
    constexpr auto k_text_input_default_border_radius = radius4(2.0f);
    constexpr auto k_text_input_default_padding = thickness4(2.0f);
    constexpr auto k_text_input_default_background_colors = state_colors_t{math::make_color32("#161b22"), math::make_color32("#1b212a"), math::make_color32("#1b212a"), math::make_color32("#1f252e")};
    constexpr auto k_text_input_default_border_colors = state_colors_t{math::make_color32("#343e4d"), math::make_color32("#56657c"), math::make_color32("#56657c"), math::make_color32("#2c333f")};
    constexpr auto k_text_input_default_focused_border_color = math::make_color32("#3d9bff");
    constexpr auto k_text_input_default_text_colors = state_colors_t{math::make_color32("#c5d0e0"), math::make_color32("#ffffff"), math::make_color32("#ffffff"), math::make_color32("#6b7788")};
    constexpr auto k_text_input_default_caret_width = 0.5f;
    constexpr auto k_text_input_default_caret_color = math::make_color32("#e6f0ff");
    constexpr auto k_text_input_default_placeholder_color = math::make_color32("#6f7d92");
    constexpr auto k_text_input_default_selection_style = selection_style_t{math::color32(0x66FF9033), radius4(1.5f)};
} // namespace tavros::ui
