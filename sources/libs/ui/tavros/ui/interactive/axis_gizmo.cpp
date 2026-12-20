// #include <tavros/ui/interactive/axis_gizmo.hpp>
//
// namespace tavros::ui
//{
//
//     namespace
//     {
//         // Sizes in pixels for a gizmo of k_design_radius, scaled with the real radius.
//         // Set it to the radius you passed to draw_world_axis.
//         constexpr float k_design_radius = 80.0f;
//         constexpr float k_line_width = 4.0f;
//         constexpr float k_pos_circle = 14.0f;
//         constexpr float k_neg_circle = 10.0f;
//         constexpr float k_pos_font_size = 9.0f;
//         constexpr float k_neg_font_size = 6.0f;
//         constexpr float k_ring_width = 2.0f;
//
//         constexpr math::color32 k_axis_colors[3] = {
//             math::color32(0xFF533AA7), // X
//             math::color32(0xFF23B06B), // Y
//             math::color32(0xFFBE833A), // Z
//         };
//
//         constexpr const char* k_labels[6] = {"X", "-X", "Y", "-Y", "Z", "-Z"};
//
//         // depth [-1..-0.2] -> alpha [0.2..1.0]
//         uint8 depth_to_alpha(float depth) noexcept
//         {
//             const float t = std::clamp(depth + 1.2f, 0.0f, 1.0f);
//             return static_cast<uint8>(t * 255.0f);
//         }
//
//         math::color32 with_alpha(math::color32 color, uint8 alpha) noexcept
//         {
//             return {color.r, color.g, color.b, alpha};
//         }
//
//         void draw_circle(renderer::ui_renderer& r, math::vec2 c, float radius, math::color32 color)
//         {
//             r.superellipse(c, {radius, 0.0f}, {0.0f, radius}, 1.0f)
//                 .fill_color(color)
//                 .draw();
//         }
//     } // namespace
//
//     math::quat axis_view_orientation(gizmo_axis axis) noexcept
//     {
//         // Quaternion arguments: x, y, z, w
//         constexpr float s = 0.70710678f;
//
//         switch (axis) {
//         case gizmo_axis::pos_x:
//             return math::quat(0.0f, 0.0f, 1.0f, 0.0f);
//         case gizmo_axis::neg_x:
//             return math::quat(0.0f, 0.0f, 0.0f, 1.0f);
//         case gizmo_axis::pos_y:
//             return math::quat(0.0f, 0.0f, -s, s);
//         case gizmo_axis::neg_y:
//             return math::quat(0.0f, 0.0f, s, s);
//         case gizmo_axis::pos_z: // top: +X right, +Y up
//             return math::quat(-0.5f, 0.5f, 0.5f, 0.5f);
//         default:                // bottom: +X right, -Y up
//             return math::quat(0.5f, -0.5f, 0.5f, 0.5f);
//         }
//     }
//
//     axis_gizmo_view::axis_gizmo_view(core::string_view name)
//         : widget(name)
//         , m_view_rotation(math::mat3(math::mat4::identity()))
//     {
//     }
//
//     void axis_gizmo_view::set_view_rotation(const math::mat3& rotation) noexcept
//     {
//         m_view_rotation = rotation;
//     }
//
//     void axis_gizmo_view::set_on_axis_click(axis_click_handler handler)
//     {
//         m_on_axis_click = std::move(handler);
//     }
//
//     void axis_gizmo_view::set_on_orbit(orbit_handler handler)
//     {
//         m_on_orbit = std::move(handler);
//     }
//
//     math::vec2 axis_gizmo_view::measure(math::vec2 available_border_box_size) noexcept
//     {
//         TAV_UNUSED(available_border_box_size);
//
//         return resolve_desired_size(math::vec2(m_default_size, m_default_size));
//     }
//
//     void axis_gizmo_view::draw(ui_context& ctx, core::flags<visual_state> inherited)
//     {
//         if (m_style_revision != ctx.style_revision()) {
//             // m_text.set_font(ctx.load_font(ctx.style().font_family));
//             m_default_size = ctx.pt_to_px(120.0f);
//             m_drag_threshold = ctx.pt_to_px(3.0f);
//             m_style_revision = ctx.style_revision();
//         }
//
//         widget::draw(ctx, inherited);
//
//
//         bool is_hovered = ctx.is_hovered(this);
//
//         auto&       r = ctx.ui_renderer();
//         const auto  c = center();
//         const float k = radius() / k_design_radius;
//         const bool  active = is_hovered || m_dragging;
//
//         // Backdrop under the cursor
//         if (active) {
//             draw_circle(r, c, radius(), math::color32(0x28FFFFFF));
//         }
//
//         const int hovered = is_hovered && !m_dragging ? pick(m_mouse_pos) : -1;
//
//         for (const auto& end : compute_ends()) {
//             const int  index = static_cast<int>(end.axis);
//             const bool positive = index % 2 == 0;
//             const bool is_hovered = index == hovered;
//             const auto base = k_axis_colors[index / 2];
//             const auto alpha = depth_to_alpha(end.depth);
//             const auto color = with_alpha(base, alpha);
//
//             if (positive) {
//                 r.line(c, end.center, k_line_width * k)
//                     .fill_color(color)
//                     .draw();
//
//                 draw_circle(r, end.center, end.radius, color);
//             } else {
//                 // Dim disk with a ring
//                 draw_circle(r, end.center, end.radius, with_alpha(base, static_cast<uint8>(alpha / 3)));
//
//                 const float inner = std::max(end.radius - k_ring_width * k, 0.0f);
//
//                 r.superellipse(end.center, {end.radius, 0.0f}, {0.0f, end.radius}, 1.0f)
//                     .cut_superellipse(end.center, {inner, 0.0f}, {0.0f, inner}, 1.0f)
//                     .fill_color(color)
//                     .draw();
//             }
//
//             // Negative axes show their label only under the cursor
//             if (positive || is_hovered) {
//                 m_text.clear();
//                 // m_text.set_font_size(ctx.pt_to_px((positive ? k_pos_font_size : k_neg_font_size) * k));
//                 // m_text.set_fill_color(0xFFFFFFFF);
//                 // m_text.append_text(k_labels[index]);
//
//                 const auto layout = m_text.layout();
//                 const auto size = layout.size();
//                 const auto origin = math::vec2(
//                     std::floor(end.center.x - layout.min.x - size.x * 0.5f),
//                     std::floor(end.center.y - layout.min.y - size.y * 0.5f)
//                 );
//                 const auto text_color = is_hovered ? math::color32(0xFFFFFFFF) : with_alpha(math::color32(0xFF000000), alpha);
//
//                 // draw_text(ctx, m_text, origin, text_color);
//             }
//         }
//     }
//
//     bool axis_gizmo_view::hit_test(math::vec2 pos) const noexcept
//     {
//         const float r = radius();
//         return math::squared_length(pos - center()) <= r * r;
//     }
//
//     bool axis_gizmo_view::on_mouse_down(const mouse_down_event_args& e)
//     {
//         if (e.button != mouse_button::primary) {
//             return false;
//         }
//
//         m_is_clicked = true;
//         m_dragging = false;
//         m_drag_total = math::vec2();
//         m_mouse_pos = e.pos;
//         m_pressed_axis = pick(e.pos);
//         return true;
//     }
//
//     bool axis_gizmo_view::on_mouse_move(const mouse_move_event_args& e)
//     {
//         m_mouse_pos = e.pos;
//         return true;
//     }
//
//     bool axis_gizmo_view::on_mouse_delta_move(const mouse_delta_move_event_args& e)
//     {
//         if (!m_is_clicked) {
//             return false;
//         }
//
//         auto delta = e.delta;
//
//         if (!m_dragging) {
//             m_drag_total += delta;
//             if (math::squared_length(m_drag_total) < m_drag_threshold * m_drag_threshold) {
//                 return false; // пока это клик
//             }
//             m_dragging = true;
//             delta = m_drag_total;
//         }
//
//         if (auto handler = m_on_orbit) {
//             delta /= 100;
//             handler(this, delta);
//         }
//         return true;
//     }
//
//     bool axis_gizmo_view::on_mouse_up(const mouse_up_event_args& e)
//     {
//         if (e.button == mouse_button::primary) {
//             m_is_clicked = false;
//             m_dragging = false;
//         }
//         return true;
//     }
//
//     bool axis_gizmo_view::on_mouse_click(const mouse_click_event_args& e)
//     {
//         // Роутер шлёт клик и после перетаскивания, если отпустили над гизмо
//         const bool dragged = math::squared_length(m_drag_total) >= m_drag_threshold * m_drag_threshold;
//
//         if (e.button != mouse_button::primary || dragged || m_pressed_axis < 0 || pick(e.pos) != m_pressed_axis) {
//             return false;
//         }
//
//         // Как в Blender: клик по оси, смотрящей на зрителя, переключает на противоположную
//         int index = m_pressed_axis;
//         for (const auto& end : compute_ends()) {
//             if (static_cast<int>(end.axis) == index && end.depth > 0.999f) {
//                 index ^= 1;
//                 break;
//             }
//         }
//
//         if (auto handler = m_on_axis_click) {
//             handler(this, static_cast<gizmo_axis>(index)); // последним
//         }
//         return true;
//     }
//
//     void axis_gizmo_view::on_mouse_capture_lost(const mouse_capture_lost_event_args&)
//     {
//         m_is_clicked = false;
//         m_dragging = false;
//     }
//
//     math::vec2 axis_gizmo_view::center() const noexcept
//     {
//         const auto cb = content_box();
//         return (cb.min + cb.max) * 0.5f;
//     }
//
//     float axis_gizmo_view::radius() const noexcept
//     {
//         const auto size = content_box().size();
//         return std::max(std::min(size.x, size.y) * 0.5f, 0.0f);
//     }
//
//     std::array<axis_gizmo_view::axis_end, 6> axis_gizmo_view::compute_ends() const noexcept
//     {
//         const math::vec3 directions[6] = {
//             {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
//         };
//
//         const auto  c = center();
//         const float k = radius() / k_design_radius;
//         const float axis_len = radius() - (k_pos_circle + k_line_width) * k;
//
//         std::array<axis_end, 6> ends;
//         for (int i = 0; i < 6; ++i) {
//             const math::vec3 v = m_view_rotation * directions[i];
//
//             ends[i] = {
//                 static_cast<gizmo_axis>(i),
//                 c + math::vec2(v.x, -v.y) * axis_len,
//                 v.z,
//                 (i % 2 == 0 ? k_pos_circle : k_neg_circle) * k
//             };
//         }
//
//         std::sort(ends.begin(), ends.end(), [](const axis_end& a, const axis_end& b) {
//             return a.depth < b.depth;
//         });
//
//         return ends;
//     }
//
//     int axis_gizmo_view::pick(math::vec2 pos) const noexcept
//     {
//         const auto ends = compute_ends();
//
//         // Nearest first
//         for (auto it = ends.rbegin(); it != ends.rend(); ++it) {
//             if (math::squared_length(pos - it->center) <= it->radius * it->radius) {
//                 return static_cast<int>(it->axis);
//             }
//         }
//
//         return -1;
//     }
//
// } // namespace tavros::ui
