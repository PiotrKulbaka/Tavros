#pragma once

#include <tavros/core/math.hpp>

namespace tavros::ui
{

    enum class widget_state : uint8
    {
        normal,
        hovered,
        pressed,
        disabled,
    };

    /// Priority: disabled > pressed > hovered > normal
    inline widget_state make_widget_state(bool enabled, bool pressed, bool hovered) noexcept
    {
        if (!enabled) {
            return widget_state::disabled;
        }
        if (pressed) {
            return widget_state::pressed;
        }
        return hovered ? widget_state::hovered : widget_state::normal;
    }

    struct state_colors
    {
        math::color32 normal;
        math::color32 hovered;
        math::color32 pressed;
        math::color32 disabled;

        math::color32 get(widget_state s) const noexcept
        {
            switch (s) {
            case widget_state::hovered:
                return hovered;
            case widget_state::pressed:
                return pressed;
            case widget_state::disabled:
                return disabled;
            default:
                return normal;
            }
        }
    };

    /// Colors of one box-like element
    struct base_style
    {
        state_colors background;
        state_colors border;
        state_colors outer_shadow;
        state_colors inner_shadow;
        float        inner_shadow_radius = 0.0f;
        float        inner_shadow_bias = 0.0f;
        float        outer_shadow_radius = 0.0f;
        float        outer_shadow_bias = 0.0f;
    };


    struct ui_palette
    {
        // Surfaces
        math::color32 window_bg = 0xff221f1e;
        math::color32 panel_bg = 0xff302d2b;
        math::color32 popup_bg = 0xff3b3634;
        math::color32 field_bg = 0xff1d1b1a;
        math::color32 field_bg_disabled = 0xff2a2726;
        math::color32 scrim = 0x99000000; // dimming behind modal windows

        // Text
        math::color32 text = 0xffe5e1df;
        math::color32 text_secondary = 0xffa8a09d;
        math::color32 text_disabled = 0xff7a736f;
        math::color32 text_placeholder = 0xff8a817d;
        math::color32 text_on_accent = 0xffffffff;
        math::color32 text_on_accent_disabled = 0xffa8938a;
        math::color32 text_on_warning = 0xff221f1e;
        math::color32 text_shadow = 0x80000000;

        // Neutral controls          normal      hovered     pressed     disabled
        state_colors control = {0xff423d3a, 0xff504945, 0xff36322f, 0xff33302e};
        state_colors border = {0xff554e4a, 0xff6a615c, 0xff554e4a, 0xff413c39};

        // Accents
        state_colors accent = {0xfff07435, 0xfff5844a, 0xffc75f2a, 0xff6e432e};
        state_colors success = {0xff42913f, 0xff4ea64a, 0xff377a34, 0xff2d472c};
        state_colors warning = {0xff228ab9, 0xff2b9ccf, 0xff1b7299, 0xff1f4551};
        state_colors danger = {0xff4f4fc9, 0xff5c5cdb, 0xff3f3fa6, 0xff32325a};

        // Items, selection, focus
        math::color32 item_hovered = 0xff3d3735;
        math::color32 item_pressed = 0xff36322f;
        math::color32 selection = 0xff6e432e;
        math::color32 selection_inactive = 0xff4b3f3a;
        math::color32 focus = 0xffffa77a;
    };

    inline const ui_palette& default_palette() noexcept
    {
        static const ui_palette palette;
        return palette;
    }


    namespace metrics
    {
        inline constexpr float font_size = 12.0f;
        inline constexpr float padding_x = 9.0f;
        inline constexpr float padding_y = 3.0f;
        inline constexpr float spacing = 4.5f;
        inline constexpr float indent = 12.0f;
        inline constexpr float border_width = 0.75f;
        inline constexpr float radius = 3.0f;
        inline constexpr float radius_small = 1.5f;
        inline constexpr float control_height = 21.0f;
        inline constexpr float check_size = 12.0f;
        inline constexpr float scrollbar_width = 7.5f;
    } // namespace metrics

} // namespace tavros::ui
