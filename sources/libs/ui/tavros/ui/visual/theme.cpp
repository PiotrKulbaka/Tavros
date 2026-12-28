#include <tavros/ui/visual/theme.hpp>

namespace tavros::ui
{
    namespace
    {
        // Theme-dependent color transformation.
        using color_shift_fn = math::color32 (*)(math::color32 color, float amount) noexcept;

        math::color32 blend(math::color32 a, math::color32 b, float t) noexcept
        {
            t = std::clamp(t, 0.0f, 1.0f);
            const auto ch = [t](uint8 x, uint8 y) -> uint8 {
                return static_cast<uint8>(std::lround(x + (y - x) * t));
            };
            return math::color32(ch(a.r, b.r), ch(a.g, b.g), ch(a.b, b.b), ch(a.a, b.a));
        }

        math::color32 color_lighten(math::color32 color, float amount) noexcept
        {
            return blend(color, math::color32(255, 255, 255, color.a), amount);
        }

        math::color32 color_darken(math::color32 color, float amount) noexcept
        {
            return blend(color, math::color32(0, 0, 0, color.a), amount);
        }

        math::color32 color_keep(math::color32 color, float amount) noexcept
        {
            TAV_UNUSED(amount);
            return color;
        }

        struct color_shift
        {
            color_shift_fn fn = color_keep;
            float          amount = 0.0f;

            math::color32 apply(math::color32 c) const noexcept
            {
                return fn(c, amount);
            }
        };

        struct theme_tones
        {
            color_shift surface_hover;

            color_shift surface_press;

            color_shift solid_hover;

            color_shift solid_press;

            color_shift solid_edge;
        };

        struct intent_palette
        {
            math::color32 solid;
            math::color32 accent;
            math::color32 focus;
        };

        // Base colors used to generate the complete UI style table.
        struct theme_palette
        {
            math::color32 window;
            math::color32 container_bg;
            math::color32 container_border;
            math::color32 control_bg;
            math::color32 control_border;
            math::color32 field_bg;
            math::color32 field_border;
            math::color32 overlay_bg;
            math::color32 overlay_border;
            math::color32 fill_bg;

            math::color32 text;
            math::color32 text_strong;
            math::color32 ink_light;
            math::color32 ink_dark;

            math::color32 ghost_wash;
            math::color32 focus_solid;
            math::color32 shadow;
            math::color32 text_shadow;
            math::color32 selection;
            math::color32 caret;

            intent_palette neutral;
            intent_palette success;
            intent_palette warning;
            intent_palette danger;
        };

        math::color32 with_alpha(math::color32 c, float a01) noexcept
        {
            return math::color32(c.r, c.g, c.b, static_cast<uint8>(std::lround(std::clamp(a01, 0.0f, 1.0f) * 255.0f)));
        }

        float luminance(math::color32 c) noexcept
        {
            return (0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b) / 255.0f;
        }

        constexpr float k_tint_bg = 0.10f;
        constexpr float k_tint_border = 0.35f;
        constexpr float k_tint_text = 0.45f;

        constexpr float k_selected_mix = 0.28f;

        constexpr float k_disabled_bg = 0.45f;
        constexpr float k_disabled_border = 0.55f;
        constexpr float k_disabled_fg = 0.60f;
        constexpr float k_disabled_solid = 0.70f;

        enum class interaction_kind
        {
            normal,
            hovered,
            pressed,
            disabled
        };

        struct surface_base
        {
            math::color32 bg;
            math::color32 border;
            bool          reacts;
        };

        const intent_palette& intent_colors(const theme_palette& p, semantic_type s) noexcept
        {
            switch (s) {
            case semantic_type::neutral:
                return p.neutral;
            case semantic_type::success:
                return p.success;
            case semantic_type::warning:
                return p.warning;
            case semantic_type::danger:
                return p.danger;
            default:
                TAV_UNREACHABLE();
            }
        }

        // Subtle surface style for secondary controls.
        void make_secondary(surface_style& st, const theme_palette& p, const theme_tones& tn, const surface_base& base, const intent_palette& in, bool is_neutral, bool selected, interaction_kind it)
        {
            const float tint = is_neutral ? 0.0f : 1.0f;

            math::color32 bg = blend(base.bg, in.accent, k_tint_bg * tint);
            math::color32 border = blend(base.border, in.accent, k_tint_border * tint);
            math::color32 fg = blend(p.text, in.accent, k_tint_text * tint);

            if (selected) {
                bg = blend(bg, in.accent, k_selected_mix);
                border = in.accent;
                fg = p.text_strong;
            }

            switch (it) {
            case interaction_kind::normal:
                break;
            case interaction_kind::hovered:
                bg = tn.surface_hover.apply(bg);
                border = selected ? tn.solid_hover.apply(in.accent) : blend(border, fg, 0.30f);
                fg = p.text_strong;
                break;
            case interaction_kind::pressed:
                bg = tn.surface_press.apply(bg);
                border = selected ? tn.solid_press.apply(in.accent) : in.accent;
                fg = blend(fg, bg, 0.15f);
                break;
            case interaction_kind::disabled:
                bg = blend(bg, p.window, k_disabled_bg);
                border = blend(border, p.window, k_disabled_border);
                fg = blend(fg, bg, k_disabled_fg);
                break;
            }

            st.background = paint_brush{bg};
            st.foreground = paint_brush{fg};
            st.border = paint_brush{border};
        }

        // Solid style with an automatically selected text color.
        void make_primary(surface_style& st, const theme_palette& p, const theme_tones& tn, math::color32 solid, const intent_palette& in, bool selected, interaction_kind it)
        {
            math::color32 bg = selected ? in.accent : solid;

            switch (it) {
            case interaction_kind::normal:
                break;
            case interaction_kind::hovered:
                bg = tn.solid_hover.apply(bg);
                break;
            case interaction_kind::pressed:
                bg = tn.solid_press.apply(bg);
                break;
            case interaction_kind::disabled:
                bg = blend(bg, p.window, k_disabled_solid);
                break;
            }

            math::color32 fg = luminance(bg) > 0.5f ? p.ink_dark : p.ink_light;
            if (it == interaction_kind::disabled) {
                fg = blend(fg, bg, 0.45f);
            }

            st.background = paint_brush{bg};
            st.foreground = paint_brush{fg};
            st.border = paint_brush{tn.solid_edge.apply(bg)};
        }

        // Transparent style whose fill appears during interaction.
        void make_ghost(surface_style& st, const theme_palette& p, const intent_palette& in, bool is_neutral, bool selected, interaction_kind it)
        {
            const math::color32 wash = is_neutral ? p.ghost_wash : in.accent;
            const math::color32 outline = is_neutral ? p.text : in.accent;

            float         bg_alpha = 0.0f;
            float         border_alpha = 0.28f;
            math::color32 bg_color = wash;
            math::color32 fg = is_neutral ? p.text : in.accent;

            if (selected) {
                bg_color = in.accent;
                bg_alpha = 0.17f;
                border_alpha = 0.90f;
                fg = blend(in.accent, p.text_strong, 0.35f);
            }

            switch (it) {
            case interaction_kind::normal:
                break;
            case interaction_kind::hovered:
                bg_alpha = selected ? 0.26f : (is_neutral ? 0.08f : 0.12f);
                border_alpha = selected ? 1.00f : 0.60f;
                fg = blend(fg, p.text_strong, 0.60f);
                break;
            case interaction_kind::pressed:
                bg_alpha = selected ? 0.34f : (is_neutral ? 0.14f : 0.20f);
                border_alpha = 0.95f;
                fg = blend(fg, p.window, 0.15f);
                break;
            case interaction_kind::disabled:
                bg_alpha = 0.0f;
                border_alpha = 0.15f;
                fg = blend(fg, p.window, 0.65f);
                break;
            }

            st.background = paint_brush{with_alpha(bg_color, bg_alpha)};
            st.foreground = paint_brush{fg};
            st.border = paint_brush{with_alpha(selected ? in.accent : outline, border_alpha)};
        }

        // Resolve every visual state into a concrete style.
        void fill_ui_theme(ui_theme& theme, const theme_palette& p, const theme_tones& tones) noexcept
        {
            for (size_t i = 0; i < ui_theme::size(); ++i) {
                const visual_state s = style_index_to_visual_state(i);
                auto&              st = theme[i];

                surface_role role = surface_role::control;
                if (s.has_flag(visual_state_flags::container)) {
                    role = surface_role::container;
                } else if (s.has_flag(visual_state_flags::field)) {
                    role = surface_role::field;
                } else if (s.has_flag(visual_state_flags::fill)) {
                    role = surface_role::fill;
                } else if (s.has_flag(visual_state_flags::overlay)) {
                    role = surface_role::overlay;
                } else if (s.has_flag(visual_state_flags::item)) {
                    role = surface_role::item;
                }

                accent_type accent = accent_type::secondary;
                if (s.has_flag(visual_state_flags::primary)) {
                    accent = accent_type::primary;
                } else if (s.has_flag(visual_state_flags::ghost)) {
                    accent = accent_type::ghost;
                }

                semantic_type semantic = semantic_type::neutral;
                if (s.has_flag(visual_state_flags::success)) {
                    semantic = semantic_type::success;
                } else if (s.has_flag(visual_state_flags::warning)) {
                    semantic = semantic_type::warning;
                } else if (s.has_flag(visual_state_flags::danger)) {
                    semantic = semantic_type::danger;
                }

                bool             selected = s.has_flag(visual_state_flags::selected);
                interaction_kind it = interaction_kind::normal;
                if (s.has_flag(visual_state_flags::disabled)) {
                    it = interaction_kind::disabled;
                } else if (s.has_flag(visual_state_flags::pressed)) {
                    it = interaction_kind::pressed;
                } else if (s.has_flag(visual_state_flags::hovered)) {
                    it = interaction_kind::hovered;
                }

                surface_base base{p.control_bg, p.control_border, true};
                switch (role) {
                case surface_role::control:
                case surface_role::fill:
                case surface_role::item:
                    break;
                case surface_role::container:
                    base = surface_base{p.container_bg, p.container_border, false};
                    break;
                case surface_role::field:
                    base = surface_base{p.field_bg, p.field_border, true};
                    break;
                case surface_role::overlay:
                    base = surface_base{p.overlay_bg, p.overlay_border, false};
                    break;
                default:
                    TAV_UNREACHABLE();
                }

                if (role == surface_role::item) {
                    accent = accent_type::ghost;
                }

                if (!base.reacts && accent == accent_type::secondary) {
                    selected = false;
                    if (it != interaction_kind::disabled) {
                        it = interaction_kind::normal;
                    }
                }

                const intent_palette& in = intent_colors(p, semantic);
                const bool            is_neutral = (semantic == semantic_type::neutral);

                const math::color32 solid = (role == surface_role::fill && is_neutral) ? in.accent : in.solid;

                switch (accent) {
                case accent_type::primary:
                    make_primary(st, p, tones, solid, in, selected, it);
                    break;
                case accent_type::secondary:
                    make_secondary(st, p, tones, base, in, is_neutral, selected, it);
                    break;
                case accent_type::ghost:
                    make_ghost(st, p, in, is_neutral, selected, it);
                    break;
                default:
                    TAV_UNREACHABLE();
                }

                if (role == surface_role::item) {
                    if (it == interaction_kind::normal || it == interaction_kind::disabled) {
                        st.background = paint_brush{};
                    }
                    st.border = paint_brush{};
                }

                const bool has_edge = (role != surface_role::fill && role != surface_role::item);
                st.border_thickness = thickness4(has_edge ? 1.0f : 0.0f);

                float radius = 4.0f;
                if (role == surface_role::overlay) {
                    radius = 6.0f;
                } else if (role == surface_role::fill) {
                    radius = 3.0f;
                }
                st.border_radius = radius4(radius);

                if (role == surface_role::fill) {
                    st.focus = paint_brush{};
                } else {
                    st.focus = paint_brush{accent == accent_type::primary ? p.focus_solid : in.focus};
                }

                st.shadow = shadow_style{};
                if (role == surface_role::overlay && it != interaction_kind::disabled) {
                    st.shadow.color = paint_brush{p.shadow};
                    st.shadow.offset = math::vec2(0.0f, 4.0f);
                    st.shadow.blur = 16.0f;
                }

                st.text_shadow = shadow_style{};
                const math::color32 under = st.background.color().a != 0 ? st.background.color() : p.window;
                if (it != interaction_kind::disabled && luminance(st.foreground.color()) > luminance(under) + 0.25f) {
                    st.text_shadow.color = paint_brush{p.text_shadow};
                    st.text_shadow.offset = math::vec2(0.0f, 1.0f);
                }

                st.text_selection = p.selection;
                st.caret = p.caret;
            }

            theme.rebake();
        }
    } // namespace

    core::unique_ptr<ui_theme> make_default_dark_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#101114");
        p.container_bg = make_color("#17191D");
        p.container_border = make_color("#2A2E35");
        p.control_bg = make_color("#22252B");
        p.control_border = make_color("#363B45");
        p.field_bg = make_color("#0E1013");
        p.field_border = make_color("#2A2E35");
        p.overlay_bg = make_color("#1C1F25");
        p.overlay_border = make_color("#3A404B");
        p.fill_bg = make_color("#20C9B0");

        p.text = make_color("#D3D7DE");
        p.text_strong = make_color("#FFFFFF");
        p.ink_light = make_color("#F4F6FA");
        p.ink_dark = make_color("#14161A");

        p.ghost_wash = make_color("#FFFFFF");
        p.focus_solid = make_color("#FFFFFF");
        p.shadow = make_color("#000000B3");
        p.text_shadow = make_color("#00000099");
        p.selection = make_color("#22A8FF70");
        p.caret = make_color("#5CD6FF");

        p.neutral.solid = make_color("#D9DCE2");
        p.neutral.accent = make_color("#22A8FF");
        p.neutral.focus = make_color("#35B6FF");

        p.success.solid = make_color("#1FB86B");
        p.success.accent = make_color("#2BDB84");
        p.success.focus = make_color("#34E592");

        p.warning.solid = make_color("#F2A20C");
        p.warning.accent = make_color("#FFB224");
        p.warning.focus = make_color("#FFB224");

        p.danger.solid = make_color("#E5334F");
        p.danger.accent = make_color("#FF4560");
        p.danger.focus = make_color("#FF4560");

        theme_tones tn{};
        tn.surface_hover = {color_lighten, 0.06f};
        tn.surface_press = {color_darken, 0.25f};
        tn.solid_hover = {color_lighten, 0.12f};
        tn.solid_press = {color_darken, 0.18f};
        tn.solid_edge = {color_lighten, 0.22f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }

    core::unique_ptr<ui_theme> make_default_light_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#D8DBE1");
        p.container_bg = make_color("#E5E8ED");
        p.container_border = make_color("#C3C8D1");
        p.control_bg = make_color("#F3F4F7");
        p.control_border = make_color("#B4BAC6");
        p.field_bg = make_color("#FFFFFF");
        p.field_border = make_color("#C3C8D1");
        p.overlay_bg = make_color("#FFFFFF");
        p.overlay_border = make_color("#AEB5C2");
        p.fill_bg = make_color("#087F70");

        p.text = make_color("#252932");
        p.text_strong = make_color("#05070B");
        p.ink_light = make_color("#F7F8FA");
        p.ink_dark = make_color("#171A20");

        p.ghost_wash = make_color("#000000");
        p.focus_solid = make_color("#0B0D11");
        p.shadow = make_color("#00000040");
        p.text_shadow = make_color("#00000066");
        p.selection = make_color("#1F6FEB4D");
        p.caret = make_color("#1457C2");

        p.neutral.solid = make_color("#3A4150");
        p.neutral.accent = make_color("#1F6FEB");
        p.neutral.focus = make_color("#1F6FEB");

        p.success.solid = make_color("#178A4E");
        p.success.accent = make_color("#12803F");
        p.success.focus = make_color("#12803F");

        p.warning.solid = make_color("#E39A00");
        p.warning.accent = make_color("#A86500");
        p.warning.focus = make_color("#C47F00");

        p.danger.solid = make_color("#D32F4A");
        p.danger.accent = make_color("#C4223F");
        p.danger.focus = make_color("#C4223F");

        theme_tones tn{};
        tn.surface_hover = {color_darken, 0.05f};
        tn.surface_press = {color_darken, 0.12f};
        tn.solid_hover = {color_lighten, 0.10f};
        tn.solid_press = {color_darken, 0.20f};
        tn.solid_edge = {color_darken, 0.25f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }

    core::unique_ptr<ui_theme> make_ember_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#14100D");
        p.container_bg = make_color("#1B1612");
        p.container_border = make_color("#2F261F");
        p.control_bg = make_color("#272019");
        p.control_border = make_color("#3D3228");
        p.field_bg = make_color("#100C09");
        p.field_border = make_color("#2F261F");
        p.overlay_bg = make_color("#221B15");
        p.overlay_border = make_color("#4A3C2F");
        p.fill_bg = make_color("#35B995");

        p.text = make_color("#DDD3C7");
        p.text_strong = make_color("#FFF7EC");
        p.ink_light = make_color("#FFF4E6");
        p.ink_dark = make_color("#1A120A");

        p.ghost_wash = make_color("#FFF1DC");
        p.focus_solid = make_color("#FFF1DC");
        p.shadow = make_color("#000000B3");
        p.text_shadow = make_color("#000000A0");
        p.selection = make_color("#FF8A3D66");
        p.caret = make_color("#FFB066");

        p.neutral.solid = make_color("#E6D9C8");
        p.neutral.accent = make_color("#FF8A3D");
        p.neutral.focus = make_color("#FFA25C");

        p.success.solid = make_color("#7FB546");
        p.success.accent = make_color("#9BD65B");
        p.success.focus = make_color("#A8E06A");

        p.warning.solid = make_color("#F2C230");
        p.warning.accent = make_color("#FFD042");
        p.warning.focus = make_color("#FFD042");

        p.danger.solid = make_color("#D9483B");
        p.danger.accent = make_color("#FF6150");
        p.danger.focus = make_color("#FF7566");

        theme_tones tn{};
        tn.surface_hover = {color_lighten, 0.07f};
        tn.surface_press = {color_darken, 0.25f};
        tn.solid_hover = {color_lighten, 0.12f};
        tn.solid_press = {color_darken, 0.18f};
        tn.solid_edge = {color_lighten, 0.20f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }

    core::unique_ptr<ui_theme> make_arctic_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#0A0F16");
        p.container_bg = make_color("#101824");
        p.container_border = make_color("#1E2C3D");
        p.control_bg = make_color("#172233");
        p.control_border = make_color("#2A3D55");
        p.field_bg = make_color("#080C12");
        p.field_border = make_color("#1E2C3D");
        p.overlay_bg = make_color("#14202F");
        p.overlay_border = make_color("#34506E");
        p.fill_bg = make_color("#36D6B2");

        p.text = make_color("#C9D8E8");
        p.text_strong = make_color("#FFFFFF");
        p.ink_light = make_color("#F2F8FF");
        p.ink_dark = make_color("#0B1420");

        p.ghost_wash = make_color("#E6F2FF");
        p.focus_solid = make_color("#FFFFFF");
        p.shadow = make_color("#000000C0");
        p.text_shadow = make_color("#000000A0");
        p.selection = make_color("#4FD1FF66");
        p.caret = make_color("#7DE3FF");

        p.neutral.solid = make_color("#CFE0F2");
        p.neutral.accent = make_color("#4FD1FF");
        p.neutral.focus = make_color("#7DE3FF");

        p.success.solid = make_color("#2DBE9A");
        p.success.accent = make_color("#3FE0B8");
        p.success.focus = make_color("#5FF0CC");

        p.warning.solid = make_color("#F0B84A");
        p.warning.accent = make_color("#FFCC5C");
        p.warning.focus = make_color("#FFCC5C");

        p.danger.solid = make_color("#E5546B");
        p.danger.accent = make_color("#FF6E86");
        p.danger.focus = make_color("#FF8498");

        theme_tones tn{};
        tn.surface_hover = {color_lighten, 0.06f};
        tn.surface_press = {color_darken, 0.30f};
        tn.solid_hover = {color_lighten, 0.12f};
        tn.solid_press = {color_darken, 0.20f};
        tn.solid_edge = {color_lighten, 0.25f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }

    core::unique_ptr<ui_theme> make_paper_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#D9D1C2");
        p.container_bg = make_color("#E7E0D2");
        p.container_border = make_color("#C9BFAC");
        p.control_bg = make_color("#F6F1E7");
        p.control_border = make_color("#BDB29C");
        p.field_bg = make_color("#FFFDF8");
        p.field_border = make_color("#C9BFAC");
        p.overlay_bg = make_color("#FFFCF5");
        p.overlay_border = make_color("#B8AC94");
        p.fill_bg = make_color("#287F69");

        p.text = make_color("#3A3228");
        p.text_strong = make_color("#1A140D");
        p.ink_light = make_color("#FBF6EC");
        p.ink_dark = make_color("#2A2218");

        p.ghost_wash = make_color("#3A2A10");
        p.focus_solid = make_color("#1A140D");
        p.shadow = make_color("#3A2A1040");
        p.text_shadow = make_color("#00000066");
        p.selection = make_color("#C2652A55");
        p.caret = make_color("#A04A18");

        p.neutral.solid = make_color("#4A3F33");
        p.neutral.accent = make_color("#B5541C");
        p.neutral.focus = make_color("#B5541C");

        p.success.solid = make_color("#5B7F2E");
        p.success.accent = make_color("#4F7A1E");
        p.success.focus = make_color("#4F7A1E");

        p.warning.solid = make_color("#D9A020");
        p.warning.accent = make_color("#9A6A00");
        p.warning.focus = make_color("#B07800");

        p.danger.solid = make_color("#B8392F");
        p.danger.accent = make_color("#A82A22");
        p.danger.focus = make_color("#A82A22");

        theme_tones tn{};
        tn.surface_hover = {color_darken, 0.05f};
        tn.surface_press = {color_darken, 0.13f};
        tn.solid_hover = {color_lighten, 0.10f};
        tn.solid_press = {color_darken, 0.20f};
        tn.solid_edge = {color_darken, 0.25f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }

    core::unique_ptr<ui_theme> make_synthwave_ui_theme()
    {
        theme_palette p{};

        p.window = make_color("#0D0618");
        p.container_bg = make_color("#150A26");
        p.container_border = make_color("#2B1650");
        p.control_bg = make_color("#1E1038");
        p.control_border = make_color("#3D2370");
        p.field_bg = make_color("#09040F");
        p.field_border = make_color("#2B1650");
        p.overlay_bg = make_color("#1A0D30");
        p.overlay_border = make_color("#5A2FA0");
        p.fill_bg = make_color("#20DDB5");

        p.text = make_color("#D8CCF0");
        p.text_strong = make_color("#FFFFFF");
        p.ink_light = make_color("#FFF2FF");
        p.ink_dark = make_color("#12061F");

        p.ghost_wash = make_color("#F0DCFF");
        p.focus_solid = make_color("#FFFFFF");
        p.shadow = make_color("#000000CC");
        p.text_shadow = make_color("#000000AA");
        p.selection = make_color("#FF2BD66E");
        p.caret = make_color("#3DF5FF");

        p.neutral.solid = make_color("#E0D0F5");
        p.neutral.accent = make_color("#FF3DCB");
        p.neutral.focus = make_color("#FF6FDA");

        p.success.solid = make_color("#19D6A0");
        p.success.accent = make_color("#2BFFC0");
        p.success.focus = make_color("#5CFFD2");

        p.warning.solid = make_color("#FFB02E");
        p.warning.accent = make_color("#FFD24A");
        p.warning.focus = make_color("#FFD24A");

        p.danger.solid = make_color("#E8333A");
        p.danger.accent = make_color("#FF4D4D");
        p.danger.focus = make_color("#FF6B6B");

        theme_tones tn{};
        tn.surface_hover = {color_lighten, 0.08f};
        tn.surface_press = {color_darken, 0.28f};
        tn.solid_hover = {color_lighten, 0.14f};
        tn.solid_press = {color_darken, 0.20f};
        tn.solid_edge = {color_lighten, 0.30f};

        auto theme = core::make_unique<ui_theme>();
        fill_ui_theme(*theme, p, tn);
        return theme;
    }
} // namespace tavros::ui
