#pragma once

#include <tavros/ui/widgets/base.hpp>

namespace tavros::ui
{

    inline constexpr size_t k_role_count = 6;        ///< control, container, field, fill, overlay, item
    inline constexpr size_t k_accent_count = 3;      ///< primary, secondary, ghost
    inline constexpr size_t k_semantic_count = 4;    ///< neutral, success, warning, danger
    inline constexpr size_t k_selected_count = 2;    ///< selected, not_selected
    inline constexpr size_t k_interaction_count = 4; ///< nomral, hovered, pressed, disabled

    inline constexpr size_t k_stylesheet_size = k_role_count * k_accent_count * k_semantic_count * k_selected_count * k_interaction_count;

    /**
     * @brief Converts an index of the style table to a visual_state that leads back to the same index.
     * @param index Index in [0, k_stylesheet_size).
     * @return The visual_state of the style. An out of range index ends in TAV_UNREACHABLE().
     */
    constexpr visual_state style_index_to_visual_state(size_t index) noexcept
    {
        const size_t interaction = index % k_interaction_count;
        index /= k_interaction_count;

        const size_t selected = index % k_selected_count;
        index /= k_selected_count;

        const size_t semantic = index % k_semantic_count;
        index /= k_semantic_count;

        const size_t accent = index % k_accent_count;
        index /= k_accent_count;

        const size_t role = index; // an index out of the table ends up in the default of the switch below

        visual_state s{};

        switch (role) {
        case 0:
            s |= visual_state_flags::control;
            break;
        case 1:
            s |= visual_state_flags::container;
            break;
        case 2:
            s |= visual_state_flags::field;
            break;
        case 3:
            s |= visual_state_flags::fill;
            break;
        case 4:
            s |= visual_state_flags::overlay;
            break;
        case 5:
            s |= visual_state_flags::item;
            break;
        default:
            TAV_UNREACHABLE();
        }

        switch (accent) {
        case 0:
            s |= visual_state_flags::primary;
            break;
        case 1:
            s |= visual_state_flags::secondary;
            break;
        case 2:
            s |= visual_state_flags::ghost;
            break;
        default:
            TAV_UNREACHABLE();
        }

        switch (semantic) {
        case 0:
            s |= visual_state_flags::neutral;
            break;
        case 1:
            s |= visual_state_flags::success;
            break;
        case 2:
            s |= visual_state_flags::warning;
            break;
        case 3:
            s |= visual_state_flags::danger;
            break;
        default:
            TAV_UNREACHABLE();
        }

        if (selected != 0) {
            s |= visual_state_flags::selected;
        }

        switch (interaction) {
        case 0:
            break;
        case 1:
            s |= visual_state_flags::hovered;
            break;
        case 2:
            s |= visual_state_flags::pressed;
            break;
        case 3:
            s |= visual_state_flags::disabled;
            break;
        default:
            TAV_UNREACHABLE();
        }

        return s;
    }

    /**
     * @brief Converts a visual_state to the index of the style table
     * @param s The resolved state of the widget.
     * @return Index in [0, k_stylesheet_size).
     */
    constexpr size_t visual_state_to_style_index(visual_state s) noexcept
    {
        // Role: the roles must not be combined, if they are, the topmost one wins.
        // Nothing set (or the `control` flag) means control
        size_t role = 0; // control
        if (s.has_flag(visual_state_flags::overlay)) {
            role = 4;
        } else if (s.has_flag(visual_state_flags::field)) {
            role = 2;
        } else if (s.has_flag(visual_state_flags::container)) {
            role = 1;
        } else if (s.has_flag(visual_state_flags::fill)) {
            role = 3;
        } else if (s.has_flag(visual_state_flags::item)) {
            role = 5;
        }

        // Accent: primary, secondary, ghost. Nothing set means secondary
        size_t accent = 1;
        if (s.has_flag(visual_state_flags::primary)) {
            accent = 0;
        } else if (s.has_flag(visual_state_flags::ghost)) {
            accent = 2;
        }

        // Semantic: neutral, success, warning, danger. Nothing set means neutral
        size_t semantic = 0;
        if (s.has_flag(visual_state_flags::success)) {
            semantic = 1;
        } else if (s.has_flag(visual_state_flags::warning)) {
            semantic = 2;
        } else if (s.has_flag(visual_state_flags::danger)) {
            semantic = 3;
        }

        const size_t selected = s.has_flag(visual_state_flags::selected) ? 1 : 0;

        // Interaction: normal, hovered, pressed, disabled. Priority: disabled > pressed > hovered
        size_t interaction = 0;
        if (s.has_flag(visual_state_flags::disabled)) {
            interaction = 3;
        } else if (s.has_flag(visual_state_flags::pressed)) {
            interaction = 2;
        } else if (s.has_flag(visual_state_flags::hovered)) {
            interaction = 1;
        }

        const size_t index = (((role * k_accent_count + accent) * k_semantic_count + semantic) * k_selected_count + selected) * k_interaction_count + interaction;

        return index;
    }

    struct paint_brush
    {
        math::color32 value{};

        constexpr math::color32 color() const noexcept
        {
            return value;
        }

        constexpr bool is_transparent() const noexcept
        {
            return value.is_transparent();
        }
    };

    struct shadow_style
    {
        paint_brush color; // transparent means there is no shadow
        math::vec2  offset{0.0f, 0.0f};
        float       blur = 0.0f;
        float       spread = 0.0f; // grows (or shrinks) the shadow box

        constexpr bool is_visible() const noexcept
        {
            return !color.is_transparent();
        }
    };

    enum class style_flag : uint8
    {
        none = 0,

        has_background = 1 << 0, // the background is not transparent
        has_border = 1 << 1,     // the thickness is not zero AND the border is not transparent
        has_shadow = 1 << 2,
        has_text_shadow = 1 << 3,
    };

    using style_flags = core::flags<style_flag>;

    struct surface_style
    {
        paint_brush   background;
        paint_brush   foreground; // text and icons that lie on this surface
        paint_brush   border;
        paint_brush   focus;
        math::color32 text_selection;
        math::color32 caret;
        thickness4    border_thickness; // zero means there is no border
        radius4       border_radius;
        shadow_style  shadow;           // the shadow of the surface
        shadow_style  text_shadow;      // the shadow of the glyphs that lie on this surface

        // Baked params
        style_flags flags;
        radius4     inner_radius;

        constexpr bool has_background() const noexcept
        {
            return flags.has_flag(style_flag::has_background);
        }
        constexpr bool has_border() const noexcept
        {
            return flags.has_flag(style_flag::has_border);
        }
        constexpr bool has_shadow() const noexcept
        {
            return flags.has_flag(style_flag::has_shadow);
        }
        constexpr bool has_text_shadow() const noexcept
        {
            return flags.has_flag(style_flag::has_text_shadow);
        }

        constexpr void bake() noexcept
        {
            flags = {};

            if (!background.is_transparent()) {
                flags |= style_flag::has_background;
            }
            if (!border_thickness.is_zero() && !border.is_transparent()) {
                flags |= style_flag::has_border;
            }
            if (shadow.is_visible()) {
                flags |= style_flag::has_shadow;
            }
            if (text_shadow.is_visible()) {
                flags |= style_flag::has_text_shadow;
            }

            inner_radius = geometry::to_inner_radius(border_radius, border_thickness);
        }
    };

    class ui_theme
    {
    public:
        ui_theme() noexcept = default;

        surface_style& operator[](size_t index) noexcept
        {
            TAV_ASSERT(index < size());
            return m_table[index];
        }

        const surface_style& operator[](size_t index) const noexcept
        {
            TAV_ASSERT(index < size());
            return m_table[index];
        }

        /// @return The number of the styles in the table.
        static constexpr size_t size() noexcept
        {
            return k_stylesheet_size;
        }

        surface_style& style(visual_state s) noexcept
        {
            return m_table[visual_state_to_style_index(s)];
        }

        const surface_style& style(visual_state s) const noexcept
        {
            return m_table[visual_state_to_style_index(s)];
        }

        void rebake() noexcept
        {
            for (auto& st : m_table) {
                st.bake();
            }
        }

    private:
        surface_style m_table[k_stylesheet_size]{};
    };

    inline constexpr auto make_color = math::make_color32;

    core::unique_ptr<ui_theme> make_default_dark_ui_theme();
    core::unique_ptr<ui_theme> make_default_light_ui_theme();
    core::unique_ptr<ui_theme> make_ember_ui_theme();
    core::unique_ptr<ui_theme> make_arctic_ui_theme();
    core::unique_ptr<ui_theme> make_paper_ui_theme();
    core::unique_ptr<ui_theme> make_synthwave_ui_theme();

} // namespace tavros::ui
