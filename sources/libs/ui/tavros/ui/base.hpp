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
    };

    enum class v_alignment : uint8
    {
        top,
        center,
        bottom,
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

        hovered = 1 << 0,  //  урсор над элементом
        pressed = 1 << 1,  // Ёлемент нажат
        focused = 1 << 2,  // Ёлемент имеет фокус клавиатуры
        disabled = 1 << 3, // Ёлемент отключен
        active = 1 << 4,   // Ёлемент активен
        selected = 1 << 5, // Ёлемент выбран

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
    constexpr float         k_debug_hit_box_line_thickness = 2.0f;

    constexpr auto k_button_default_font_size = 10.0f;
    constexpr auto k_button_default_border_thickness = thickness4(2.0f);
    constexpr auto k_button_default_border_radius = radius4(8.0f);
    constexpr auto k_button_default_padding = thickness4(26.0f, 8.0f);
    constexpr auto k_button_default_background_colors = state_colors_t{math::make_color32("#493d41"), math::make_color32("#695c63"), math::make_color32("#dfaf7e"), math::make_color32("#534850")};
    constexpr auto k_button_default_border_colors = state_colors_t{math::make_color32("#544147"), math::make_color32("#7a6d74"), math::make_color32("#cea884"), math::make_color32("#564952")};
    constexpr auto k_button_default_text_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#492600"), math::make_color32("#b0a5ad")};

    constexpr auto k_mark_indicator_default_size = 24.0f;
    constexpr auto k_mark_indicator_default_border_thickness = thickness4(2.0f);
    constexpr auto k_mark_indicator_unchecked_default_background_colors = state_colors_t{math::make_color32("#3a3034"), math::make_color32("#4a3f44"), math::make_color32("#695c63"), math::make_color32("#534850")};
    constexpr auto k_mark_indicator_unchecked_default_border_colors = state_colors_t{math::make_color32("#7a6d74"), math::make_color32("#a09299"), math::make_color32("#cea884"), math::make_color32("#564952")};
    constexpr auto k_mark_indicator_unchecked_default_mark_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#fff5f7"), math::make_color32("#b0a5ad")};
    constexpr auto k_mark_indicator_checked_default_background_colors = state_colors_t{math::make_color32("#dfaf7e"), math::make_color32("#e8bf94"), math::make_color32("#cea884"), math::make_color32("#534850")};
    constexpr auto k_mark_indicator_checked_default_border_colors = state_colors_t{math::make_color32("#cea884"), math::make_color32("#f0cfa8"), math::make_color32("#b89470"), math::make_color32("#564952")};
    constexpr auto k_mark_indicator_checked_default_mark_colors = state_colors_t{math::make_color32("#492600"), math::make_color32("#492600"), math::make_color32("#492600"), math::make_color32("#b0a5ad")};

    constexpr auto k_checkbox_default_font_size = 10.0f;
    constexpr auto k_checkbox_default_mark_gap = 16.0f;
    constexpr auto k_checkbox_default_padding = thickness4(4.0f);
    constexpr auto k_checkbox_default_text_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#efe5e7"), math::make_color32("#b0a5ad")};

    constexpr auto k_radio_button_default_font_size = 10.0f;
    constexpr auto k_radio_button_default_mark_gap = 16.0f;
    constexpr auto k_radio_button_default_padding = thickness4(4.0f);
    constexpr auto k_radio_button_default_text_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#efe5e7"), math::make_color32("#b0a5ad")};

    //// Unchecked: a dark disc with a gray ring, the mark is not drawn
    // constexpr auto k_radio_button_unchecked_default_background_colors = state_colors_t{math::make_color32("#3a3034"), math::make_color32("#4a3f44"), math::make_color32("#695c63"), math::make_color32("#534850")};
    // constexpr auto k_radio_button_unchecked_default_border_colors = state_colors_t{math::make_color32("#7a6d74"), math::make_color32("#a09299"), math::make_color32("#cea884"), math::make_color32("#564952")};
    // constexpr auto k_radio_button_unchecked_default_mark_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#fff5f7"), math::make_color32("#b0a5ad")};

    //// Checked: the same dark disc, an accent ring and an accent dot
    // constexpr auto k_radio_button_checked_default_background_colors = state_colors_t{math::make_color32("#3a3034"), math::make_color32("#4a3f44"), math::make_color32("#695c63"), math::make_color32("#534850")};
    // constexpr auto k_radio_button_checked_default_border_colors = state_colors_t{math::make_color32("#dfaf7e"), math::make_color32("#e8bf94"), math::make_color32("#cea884"), math::make_color32("#564952")};
    // constexpr auto k_radio_button_checked_default_mark_colors = state_colors_t{math::make_color32("#dfaf7e"), math::make_color32("#e8bf94"), math::make_color32("#cea884"), math::make_color32("#b0a5ad")};

    constexpr auto k_separator_default_thickness = 2.0f;
    constexpr auto k_separator_default_spacing = 6.0f;
    constexpr auto k_separator_default_color = math::make_color32("#695c63");

    constexpr auto k_label_edit_default_selection_color = math::make_color32("#3878D8");

    struct selection_style_t
    {
        math::color32 color;
        radius4       radius;
    };

    constexpr auto k_text_input_default_font_size = 10.0f;
    constexpr auto k_text_input_default_width = 200.0f;
    constexpr auto k_text_input_default_border_thickness = thickness4(2.0f);
    constexpr auto k_text_input_default_border_radius = radius4(4.0f);
    constexpr auto k_text_input_default_padding = thickness4(4.0f);
    constexpr auto k_text_input_default_background_colors = state_colors_t{math::make_color32("#3a3034"), math::make_color32("#423739"), math::make_color32("#423739"), math::make_color32("#534850")};
    constexpr auto k_text_input_default_border_colors = state_colors_t{math::make_color32("#544147"), math::make_color32("#7a6d74"), math::make_color32("#7a6d74"), math::make_color32("#564952")};
    constexpr auto k_text_input_default_focused_border_color = math::make_color32("#cea884");
    constexpr auto k_text_input_default_text_colors = state_colors_t{math::make_color32("#cec3bf"), math::make_color32("#fff5f7"), math::make_color32("#fff5f7"), math::make_color32("#b0a5ad")};
    constexpr auto k_text_input_default_caret_width = 1.0f;
    constexpr auto k_text_input_default_caret_color = math::make_color32("#fff5f7");
    constexpr auto k_text_input_default_placeholder_color = math::make_color32("#8a8a93");
    constexpr auto k_text_input_default_selection_style = selection_style_t{math::color32(0x66FF9033), radius4(3.0f)};
} // namespace tavros::ui
