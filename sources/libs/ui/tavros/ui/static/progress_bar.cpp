// #include <tavros/ui/static/progress_bar.hpp>
//
// #include <algorithm>
//
// namespace tavros::ui
//{
//
//     namespace
//     {
//         /// Gives the fill a part of the content box of the track
//         class fill_layouter final : public basic_layouter
//         {
//         public:
//             explicit fill_layouter(const progress_bar& bar) noexcept
//                 : m_bar(bar)
//             {
//             }
//
//             math::vec2 measure(widget&, ui_context&, math::vec2) noexcept override
//             {
//                 return math::vec2(0.0f); // the fill never asks for space
//             }
//
//             math::vec2 arrange(widget& parent, aabb2 content_bounds) noexcept override
//             {
//                 // The border is not a part of the padding: keep the fill inside of it
//                 const auto  area = content_bounds.shrinked(m_bar.border());
//                 const float f = m_bar.fraction();
//
//                 aabb2 fill = area;
//                 if (m_bar.orientation() == progress_orient::horizontal) {
//                     fill.right = area.left + area.width() * f;
//                 } else {
//                     fill.top = area.bottom - area.height() * f;
//                 }
//
//                 for (auto& child : parent.children()) {
//                     child.arrange(fill);
//                 }
//                 return fill.size();
//             }
//
//         private:
//             const progress_bar& m_bar;
//         };
//     } // namespace
//
//     progress_bar::progress_bar()
//         : m_orient(progress_orient::horizontal)
//         , m_value(0.0f)
//         , m_min(0.0f)
//         , m_max(1.0f)
//         , m_thickness(k_progress_bar_default_thickness)
//         , m_corner_radius(k_progress_bar_default_corner_radius)
//         , m_fill_color(k_progress_bar_default_fill_color)
//     {
//         update_geometry();
//     }
//
//     void progress_bar::set_value(float value) noexcept
//     {
//         m_value = std::clamp(value, m_min, std::max(m_min, m_max));
//     }
//
//     float progress_bar::value() const noexcept
//     {
//         return m_value;
//     }
//
//     void progress_bar::set_range(float min_value, float max_value) noexcept
//     {
//         m_min = min_value;
//         m_max = max_value;
//         set_value(m_value);
//     }
//
//     float progress_bar::min_value() const noexcept
//     {
//         return m_min;
//     }
//
//     float progress_bar::max_value() const noexcept
//     {
//         return m_max;
//     }
//
//     float progress_bar::fraction() const noexcept
//     {
//         const float range = m_max - m_min;
//         if (range <= 0.0f) {
//             return 0.0f;
//         }
//         return std::clamp((m_value - m_min) / range, 0.0f, 1.0f);
//     }
//
//     void progress_bar::set_orientation(progress_orient orient) noexcept
//     {
//         if (m_orient == orient) {
//             return;
//         }
//         m_orient = orient;
//         update_geometry();
//     }
//
//     progress_orient progress_bar::orientation() const noexcept
//     {
//         return m_orient;
//     }
//
//     void progress_bar::set_thickness(float thickness) noexcept
//     {
//         if (m_thickness == thickness) {
//             return;
//         }
//         m_thickness = thickness;
//         update_geometry();
//     }
//
//     float progress_bar::thickness() const noexcept
//     {
//         return m_thickness;
//     }
//
//     void progress_bar::set_fill_color(math::color32 color) noexcept
//     {
//         m_fill_color = color;
//     }
//
//     math::color32 progress_bar::fill_color() const noexcept
//     {
//         return m_fill_color;
//     }
//
//     void progress_bar::set_track_color(math::color32 color) noexcept
//     {
//         set_background_color(color);
//     }
//
//     void progress_bar::set_corner_radius(float radius) noexcept
//     {
//         m_corner_radius = radius;
//         set_border_radius(radius4(radius));
//     }
//
//     void progress_bar::draw(ui_context& ctx, visual_state state)
//     {
//         panel::draw(ctx, state); // the track and its border
//
//         const float f = fraction();
//         if (f <= 0.0f) {
//             return;
//         }
//
//         // The border is not a part of the padding: keep the fill inside of it
//         const auto area = content_box().shrinked(border());
//
//         aabb2 fill = area;
//         if (m_orient == progress_orient::horizontal) {
//             fill.right = area.left + area.width() * f;
//         } else {
//             fill.top = area.bottom - area.height() * f;
//         }
//
//         if (fill.width() <= 0.0f || fill.height() <= 0.0f) {
//             return;
//         }
//
//         // The corners of the fill cannot be rounder than the fill itself
//         const float max_r = 0.5f * std::min(fill.width(), fill.height());
//         const float r = std::max(0.0f, std::min(m_corner_radius, max_r));
//
//         ctx.ui_renderer().rect(fill, radius4(r)).fill_color(m_fill_color).draw();
//     }
//
//     void progress_bar::update_geometry() noexcept
//     {
//         // Along the bar: min size and stretch. Across the bar: fixed thickness.
//         if (m_orient == progress_orient::horizontal) {
//             set_size(math::vec2(0.0f, m_thickness));
//             set_min_size(math::vec2(k_progress_bar_default_min_length, 0.0f));
//             set_horizontal_alignment(alignment::stretch);
//             if (vertical_alignment() == alignment::stretch) {
//                 set_vertical_alignment(alignment::top);
//             }
//         } else {
//             set_size(math::vec2(m_thickness, 0.0f));
//             set_min_size(math::vec2(0.0f, k_progress_bar_default_min_length));
//             set_vertical_alignment(alignment::stretch);
//             if (horizontal_alignment() == alignment::stretch) {
//                 set_horizontal_alignment(alignment::left);
//             }
//         }
//     }
//
// } // namespace tavros::ui
