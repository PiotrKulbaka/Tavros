#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>

namespace tavros::ui
{
    /**
     * @brief A single icon.
     */
    class icon_view : public panel
    {
    public:
        explicit icon_view(icon_kind icon = icon_kind::none);
        ~icon_view() noexcept override = default;

        /// @brief Sets the icon. icon_kind::none draws nothing.
        void set_icon(icon_kind icon) noexcept;

        icon_kind kind() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        icon_kind m_kind;
    };

} // namespace tavros::ui
