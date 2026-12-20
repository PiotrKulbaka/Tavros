#pragma once

#include <tavros/ui/widget.hpp>

namespace tavros::ui
{

    /**
     * @brief Container with a background.
     *
     * @details Draws a background with rounded corners and, if the border of the widget is not zero,
     *          a border around it. The width of the border is the border of the widget.
     */
    class panel : public widget
    {
    public:
        explicit panel();
        ~panel() noexcept override;

        /// @brief Sets the color of the background.
        void set_background_color(math::color32 color) noexcept;

        /// @brief Returns the color of the background.
        math::color32 background_color() const noexcept;

        /// @brief Sets the color of the border.
        void set_border_color(math::color32 color) noexcept;

        /// @brief Returns the color of the border.
        math::color32 border_color() const noexcept;

        void set_border(thickness4 thickness) noexcept;

        thickness4 border() const noexcept;

        /// @brief Sets the radii of the corners of the border box.
        void set_border_radius(const radius4& radius) noexcept;

        /// @brief Returns the radii of the corners of the border box.
        radius4 border_radius() const noexcept;

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    private:
        math::color32 m_background_color;
        math::color32 m_border_color;
        radius4       m_border_radius;
        thickness4    m_border;
    };

} // namespace tavros::ui
