#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>

namespace tavros::ui
{

    /**
     * @brief Bar that shows how far a process has come.
     *
     * @details A panel (the track) with a child panel (the fill). The fill takes a part of the content
     *          box of the track: the border is excluded, so is the padding, which works as a gap
     *          between the track and the fill. The background color is the color of the track.
     *
     *          Along the bar the size is by min size (it grows with the parent through stretch),
     *          across it the size is fixed by the thickness.
     *
     * @note A change of the value invalidates the layout (the fill is placed by the layouter),
     *       so it is skipped when the fraction does not change.
     */
    class progress_bar : public panel
    {
    public:
        explicit progress_bar(orientation_axis orient = orientation_axis::horizontal);
        ~progress_bar() noexcept override = default;

        /// @brief Sets the direction of the bar.
        void set_orientation(orientation_axis orient) noexcept;

        /// @brief Returns the direction of the bar.
        orientation_axis orientation() const noexcept;

        /// @brief Sets the thickness of the line.
        void set_thickness(float thickness) noexcept;

        /// @brief Returns the thickness of the line.
        float thickness() const noexcept;

        /// @brief Sets the value, it is clamped to the range.
        void set_value(float value) noexcept;

        /// @brief Returns the value.
        float value() const noexcept;

        /// @brief Sets the range of the value. If max <= min the bar is always empty.
        void set_range(float min_value, float max_value) noexcept;

        float min_value() const noexcept;
        float max_value() const noexcept;

        /// @brief Returns the part that is filled, from 0 to 1.
        float fraction() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        void update_geometry() noexcept;

    private:
        orientation_axis m_orient;
        float            m_value;
        float            m_min;
        float            m_max;
        float            m_thickness;
    };

} // namespace tavros::ui
