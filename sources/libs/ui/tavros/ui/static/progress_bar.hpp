// #pragma once
//
// #include <tavros/ui/static/panel.hpp>
//
// namespace tavros::ui
//{
//
//     /// Direction in which the bar fills up.
//     enum class progress_orient : uint8
//     {
//         horizontal, ///< Fills from left to right.
//         vertical,   ///< Fills from bottom to top.
//     };
//
//     /**
//      * @brief Bar that shows how far a process has come.
//      *
//      * @details A panel (the track) with a child panel (the fill). The fill takes a part of the content
//      *          box of the track: the border is excluded, so is the padding, which works as a gap
//      *          between the track and the fill. The background color is the color of the track.
//      *
//      *          Along the bar the size is by min size (it grows with the parent through stretch),
//      *          across it the size is fixed by the thickness.
//      *
//      * @note A change of the value invalidates the layout (the fill is placed by the layouter),
//      *       so it is skipped when the fraction does not change.
//      */
//     class progress_bar : public panel
//     {
//     public:
//         explicit progress_bar();
//         ~progress_bar() noexcept override = default;
//
//         /// @brief Sets the value, it is clamped to the range.
//         void set_value(float value) noexcept;
//
//         /// @brief Returns the value.
//         float value() const noexcept;
//
//         /// @brief Sets the range of the value. If max <= min the bar is always empty.
//         void set_range(float min_value, float max_value) noexcept;
//
//         float min_value() const noexcept;
//         float max_value() const noexcept;
//
//         /// @brief Returns the part that is filled, from 0 to 1.
//         float fraction() const noexcept;
//
//         /// @brief Sets the direction of the bar.
//         void set_orientation(progress_orient orient) noexcept;
//
//         progress_orient orientation() const noexcept;
//
//         /// @brief Sets the size across the bar.
//         void set_thickness(float thickness) noexcept;
//
//         float thickness() const noexcept;
//
//         /// @brief Sets the color of the fill.
//         void set_fill_color(math::color32 color) noexcept;
//
//         math::color32 fill_color() const noexcept;
//
//         /// @brief Sets the color of the track, the same as the background color.
//         void set_track_color(math::color32 color) noexcept;
//
//         /// @brief Sets the radius of all corners of the track, the fill follows it.
//         void set_corner_radius(float radius) noexcept;
//
//         void draw(ui_context& ctx, visual_state state) override;
//
//     private:
//         void update_geometry() noexcept;
//
//     private:
//         progress_orient m_orient;
//         float           m_value;
//         float           m_min;
//         float           m_max;
//         float           m_thickness;
//         float           m_corner_radius;
//         math::color32   m_fill_color;
//     };
//
// } // namespace tavros::ui
