// #include <tavros/ui/interactive/splitter.hpp>
//
// namespace tavros::ui
//{
//
//     namespace
//     {
//         constexpr math::color32 k_handle_color(0xFF1D1B1A);
//         constexpr math::color32 k_handle_hovered(0xFF625752);
//         constexpr math::color32 k_handle_dragged(0xFFF07435);
//
//         /// Size added by the margin of the view
//         math::vec2 margin_size(const view& v) noexcept
//         {
//             return v.margin_box().size() - v.border_box().size();
//         }
//
//         void arrange_pane(view& v, geometry::aabb2 area) noexcept
//         {
//             // arrange() expects a border box, so the margin is subtracted from the area
//             const auto min = area.min + (v.border_box().min - v.margin_box().min);
//             const auto max = area.max - (v.margin_box().max - v.border_box().max);
//
//             v.arrange(geometry::aabb2(min.x, min.y, std::max(min.x, max.x), std::max(min.y, max.y)));
//         }
//     } // namespace
//
//     splitter_view::splitter_view(core::string_view name, split_orientation orientation)
//         : view(name)
//         , m_orientation(orientation)
//     {
//     }
//
//     void splitter_view::set_orientation(split_orientation orientation) noexcept
//     {
//         m_orientation = orientation;
//     }
//
//     void splitter_view::set_ratio(float ratio) noexcept
//     {
//         m_anchor = split_anchor::ratio;
//         m_value = std::clamp(ratio, 0.0f, 1.0f);
//     }
//
//     void splitter_view::set_first_size(float size_pt) noexcept
//     {
//         m_anchor = split_anchor::first;
//         m_value = std::max(size_pt, 0.0f);
//     }
//
//     void splitter_view::set_second_size(float size_pt) noexcept
//     {
//         m_anchor = split_anchor::second;
//         m_value = std::max(size_pt, 0.0f);
//     }
//
//     void splitter_view::set_min_sizes(float first_pt, float second_pt) noexcept
//     {
//         m_min_first = std::max(first_pt, 0.0f);
//         m_min_second = std::max(second_pt, 0.0f);
//     }
//
//     split_anchor splitter_view::anchor() const noexcept
//     {
//         return m_anchor;
//     }
//
//     float splitter_view::position() const noexcept
//     {
//         return m_value;
//     }
//
//     math::vec2 splitter_view::measure(math::vec2 available_border_box_size) noexcept
//     {
//         const auto available = resolve_content_avail(available_border_box_size);
//         const auto panes = compute_panes(geometry::aabb2(0.0f, 0.0f, available.x, available.y));
//
//         const auto measure_pane = [](view& v, geometry::aabb2 area) {
//             const auto size = area.size() - margin_size(v);
//             v.measure(math::vec2(std::max(size.x, 0.0f), std::max(size.y, 0.0f)));
//         };
//
//         if (panes.first) {
//             measure_pane(*panes.first, panes.first_area);
//         }
//         if (panes.second) {
//             measure_pane(*panes.second, panes.second_area);
//         }
//
//         // The splitter fills all the offered space
//         return resolve_desired_size(available);
//     }
//
//     void splitter_view::arrange(geometry::aabb2 border_box_bounds) noexcept
//     {
//         view::arrange(border_box_bounds);
//
//         const auto panes = compute_panes(content_box());
//         m_has_handle = panes.first && panes.second;
//         m_handle = panes.handle;
//
//         if (panes.first) {
//             arrange_pane(*panes.first, panes.first_area);
//         }
//         if (panes.second) {
//             arrange_pane(*panes.second, panes.second_area);
//         }
//     }
//
//     void splitter_view::draw(ui_context& ctx, core::flags<visual_state> inherited)
//     {
//         if (m_style_revision != ctx.style_revision()) {
//             m_scale = ctx.pt_to_px(1.0f);
//             m_handle_size = std::max(1.0f, std::round(ctx.pt_to_px(3.0f)));
//             m_style_revision = ctx.style_revision();
//         }
//
//         // view::draw is not called: every child must be clipped by its own pane
//         const auto panes = compute_panes(content_box());
//         auto&      r = ctx.ui_renderer();
//
//         const auto draw_pane = [&](view& v, geometry::aabb2 area) {
//             r.push_scissor_rect(area);
//             v.draw(ctx, inherited);
//             r.pop_scissor_rect();
//         };
//
//         if (panes.first) {
//             draw_pane(*panes.first, panes.first_area);
//         }
//         if (panes.second) {
//             draw_pane(*panes.second, panes.second_area);
//         }
//
//         if (m_has_handle) {
//             bool is_hovered = ctx.is_hovered(this);
//             bool wants_resize_cursor = m_dragging || (is_hovered && is_enabled() && handle_contains(m_mouse_pos));
//
//             const auto color = m_dragging          ? k_handle_dragged
//                              : wants_resize_cursor ? k_handle_hovered
//                                                    : k_handle_color;
//             r.rect(m_handle)
//                 .fill_color(color)
//                 .draw();
//         }
//     }
//
//     bool splitter_view::on_mouse_down(const mouse_down_event_args& e)
//     {
//         const auto pos = e.pos;
//
//         if (!is_enabled() || e.button != mouse_button::primary || !handle_contains(pos)) {
//             return false;
//         }
//
//         m_mouse_pos = pos;
//         m_grab_offset = along(pos) - along(m_handle.min);
//         m_dragging = true;
//         m_is_clicked = true;
//         return true;
//     }
//
//     bool splitter_view::on_mouse_move(const mouse_move_event_args& e)
//     {
//         m_mouse_pos = e.pos;
//
//         if (!m_dragging) {
//             return false;
//         }
//
//         const auto  cb = content_box();
//         const float available = std::max(along(cb.size()) - m_handle_size, 0.0f);
//         const float first = clamp_first(along(m_mouse_pos) - along(cb.min) - m_grab_offset, available);
//
//         // Applied by the next layout pass
//         if (m_anchor == split_anchor::ratio) {
//             m_value = available > 0.0f ? first / available : m_value;
//         } else if (m_anchor == split_anchor::first) {
//             m_value = first / m_scale;
//         } else {
//             m_value = (available - first) / m_scale;
//         }
//         return true;
//     }
//
//     bool splitter_view::on_mouse_up(const mouse_up_event_args& e)
//     {
//         if (e.button == mouse_button::primary) {
//             m_dragging = false;
//             m_is_clicked = false;
//         }
//         return true;
//     }
//
//     splitter_view::panes_t splitter_view::compute_panes(geometry::aabb2 area) noexcept
//     {
//         // Adapt if your hierarchy names it differently
//         view* first = first_child();
//         view* second = first ? first->next() : nullptr;
//
//         panes_t panes;
//         panes.first = first && first->is_visible() ? first : nullptr;
//         panes.second = second && second->is_visible() ? second : nullptr;
//         panes.first_area = area;
//         panes.second_area = area;
//
//         if (!panes.first || !panes.second) {
//             return panes;
//         }
//
//         const float size = first_size(along(area.size()));
//
//         if (m_orientation == split_orientation::horizontal) {
//             const float begin = area.min.x + size;
//             const float end = std::min(begin + m_handle_size, area.max.x);
//
//             panes.first_area = geometry::aabb2(area.min.x, area.min.y, begin, area.max.y);
//             panes.handle = geometry::aabb2(begin, area.min.y, end, area.max.y);
//             panes.second_area = geometry::aabb2(end, area.min.y, area.max.x, area.max.y);
//         } else {
//             const float begin = area.min.y + size;
//             const float end = std::min(begin + m_handle_size, area.max.y);
//
//             panes.first_area = geometry::aabb2(area.min.x, area.min.y, area.max.x, begin);
//             panes.handle = geometry::aabb2(area.min.x, begin, area.max.x, end);
//             panes.second_area = geometry::aabb2(area.min.x, end, area.max.x, area.max.y);
//         }
//
//         return panes;
//     }
//
//     float splitter_view::along(math::vec2 v) const noexcept
//     {
//         return m_orientation == split_orientation::horizontal ? v.x : v.y;
//     }
//
//     float splitter_view::clamp_first(float first, float available) const noexcept
//     {
//         const float min_first = m_min_first * m_scale;
//         const float min_second = m_min_second * m_scale;
//         const float max_first = available - min_second;
//
//         // Not enough space for both minimums: share it proportionally
//         if (max_first < min_first) {
//             return std::floor(available * min_first / (min_first + min_second));
//         }
//
//         return std::floor(std::clamp(first, min_first, max_first));
//     }
//
//     float splitter_view::first_size(float total) const noexcept
//     {
//         const float available = std::max(total - m_handle_size, 0.0f);
//
//         float preferred = 0.0f;
//         if (m_anchor == split_anchor::ratio) {
//             preferred = std::round(available * m_value);
//         } else if (m_anchor == split_anchor::first) {
//             preferred = std::round(m_value * m_scale);
//         } else {
//             preferred = std::round(available - m_value * m_scale);
//         }
//
//         // The stored value is not changed, so it is restored when the space returns
//         return clamp_first(preferred, available);
//     }
//
//     bool splitter_view::handle_contains(math::vec2 pos) const noexcept
//     {
//         return m_has_handle
//             && pos.x >= m_handle.min.x && pos.x < m_handle.max.x
//             && pos.y >= m_handle.min.y && pos.y < m_handle.max.y;
//     }
//
// } // namespace tavros::ui
