#pragma once

#include "style.hpp"
#include <tavros/core/fixed_string.hpp>

namespace tavros::ui
{

    struct state_colors_t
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

    struct widget_colors_t
    {
        state_colors_t background;
        state_colors_t border;
        state_colors_t text;
    };

    // Colors are ABGR
    struct ui_style
    {
        // Surfaces
        math::color32 window_bg = 0xff221f1e;
        math::color32 panel_bg = 0xff302d2b;
        math::color32 field_bg = 0xff1d1b1a;

        // Text
        math::color32 text = 0xffe5e1df;
        math::color32 text_secondary = 0xffa8a09d;
        math::color32 text_disabled = 0xff7a736f;
        math::color32 text_shadow = 0x80000000;

        // Accents
        math::color32 accent = 0xfff07435;
        math::color32 focus_border = 0xffffa77a;
        math::color32 selection = 0xff6e432e;
        math::color32 success = 0xff65ad5f;
        math::color32 warning = 0xff58aed6;
        math::color32 error = 0xff5c5cdb;

        // Regular controls
        widget_colors_t secondary = {
            {0xff423d3a, 0xff504945, 0xff36322f, 0xff33302e},
            {0xff554e4a, 0xff6a615c, 0xff554e4a, 0xff413c39},
            {0xffe5e1df, 0xffffffff, 0xffe5e1df, 0xff7a736f},
        };

        // Main action controls
        widget_colors_t primary = {
            {0xfff07435, 0xfff5844a, 0xffc75f2a, 0xff6e432e},
            {0xfff07435, 0xfff5844a, 0xffc75f2a, 0xff6e432e},
            {0xffffffff, 0xffffffff, 0xffffffff, 0xffa8938a},
        };

        // Metrics, px
        float radius = 12.0f;
        float radius_small = 6.0f;
        float border_width = 1.0f;
        float padding_x = 12.0f;
        float padding_y = 4.0f;
        float spacing = 6.0f;
        float indent = 16.0f;
        float control_height = 28.0f;
        float scrollbar_width = 10.0f;

        // Font (empty family = default font)
        core::short_string font_family = "fonts.roboto-medium";
        float              font_size = 12.0f;
    };

} // namespace tavros::ui
