#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>

namespace tavros::ui
{

    /**
     * @brief Static divider line with spaces around it.
     *
     * @details A panel: the background is the line. The line has a fixed thickness and fills the space
     *          that is offered along it. The space around the line (before and after it, across the line)
     *          is the margin of the widget, so use set_spacing() instead of set_margin().
     *
     * @note The length of the line is the space offered by the parent. A container whose size is
     *       made of its children and has no explicit size gets as wide as the space offered to it.
     */
    class separator : public panel
    {
    public:
        explicit separator(orientation_axis orient = orientation_axis::horizontal) noexcept;
        ~separator() noexcept override = default;

        /// @brief Sets the direction of the line.
        void set_orientation(orientation_axis orient) noexcept;

        /// @brief Returns the direction of the line.
        orientation_axis orientation() const noexcept;

        /// @brief Sets the thickness of the line.
        void set_thickness(float thickness) noexcept;

        /// @brief Returns the thickness of the line.
        float thickness() const noexcept;

        /// @brief Sets the space before and after the line, across it.
        void set_spacing(float spacing) noexcept;

        /// @brief Returns the space before and after the line.
        float spacing() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        /// @brief Applies the orientation, the thickness and the spacing to the size and the margin.
        void update_geometry() noexcept;

    private:
        orientation_axis m_orient;
        float            m_thickness;
        float            m_spacing;
    };

} // namespace tavros::ui
