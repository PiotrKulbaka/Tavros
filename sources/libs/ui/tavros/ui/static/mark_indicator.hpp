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
        explicit mark_indicator();
        ~mark_indicator() noexcept override = default;

        void set_round(bool round) noexcept;

        /// @brief Sets the mark inside the disc.
        void set_mark(mark_kind kind) noexcept;

        /// @brief Returns the mark inside the disc.
        mark_kind mark() const noexcept;

        void draw(ui_context& ctx, visual_state state) override;

    private:
        mark_kind m_mark;
        bool      m_is_round;
    };

} // namespace tavros::ui
