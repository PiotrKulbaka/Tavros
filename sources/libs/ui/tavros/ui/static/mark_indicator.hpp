#pragma once

#include <tavros/ui/static/panel.hpp>

namespace tavros::ui
{

    /// Mark inside a mark indicator.
    enum class mark_kind : uint8
    {
        none,  ///< Nothing is drawn, the indicator uses the unchecked style.
        check, ///< Tick: a checked checkbox.
        dash,  ///< Dash: a partially checked checkbox.
        dot,   ///< Dot: a selected radio button.
    };

    /// Colors of a mark indicator by the state of the widget.
    struct mark_style_t
    {
        state_colors_t background; ///< Fill of the disc.
        state_colors_t border;     ///< Ring around the disc.
        state_colors_t mark;       ///< Tick, dash or dot.
    };

    /**
     * @brief Round indicator of a checkbox, a partially checked checkbox or a radio button.
     *
     * @details A panel with a fixed size and a border radius of half of it, so it is a disc. The width of
     *          the ring is the border of the widget. The mark inside is chosen with set_mark(): with
     *          mark_kind::none the unchecked style is used, with any other mark the checked style.
     *          The indicator does not react to the mouse itself, the widget that owns it does.
     */
    class mark_indicator : public panel
    {
    public:
        explicit mark_indicator(core::string_view name);
        ~mark_indicator() noexcept override = default;

        void set_mark_square(bool square) noexcept;

        /// @brief Sets the fixed size of the disc: the size is a square and the border radius is half of it.
        void set_diameter(float diameter) noexcept;

        /// @brief Sets the mark inside the disc.
        void set_mark(mark_kind kind) noexcept;

        /// @brief Returns the mark inside the disc.
        mark_kind mark() const noexcept;

        /// @brief Sets the colors that are used while there is no mark.
        void set_unchecked_style(const mark_style_t& style) noexcept;

        /// @brief Sets the colors that are used while there is a mark.
        void set_checked_style(const mark_style_t& style) noexcept;

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    private:
        mark_kind    m_mark;
        mark_style_t m_unchecked_style;
        mark_style_t m_checked_style;
        bool         m_is_bg_square;
        float        m_diameter;
    };

} // namespace tavros::ui
