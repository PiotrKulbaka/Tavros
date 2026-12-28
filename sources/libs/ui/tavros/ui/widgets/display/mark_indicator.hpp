#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>

namespace tavros::ui
{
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
        void set_icon(icon_kind icon) noexcept;

        /// @brief Returns the mark inside the disc.
        icon_kind icon() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        icon_kind m_kind;
        bool      m_is_round;
    };

} // namespace tavros::ui
