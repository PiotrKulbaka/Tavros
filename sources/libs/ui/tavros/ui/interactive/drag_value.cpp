// #include <tavros/ui/interactive/drag_value.hpp>
//
// #include <tavros/ui/visual/text_draw.hpp>
//
// namespace tavros::ui
//{
//
//     namespace
//     {
//         constexpr double k_fine_factor = 0.1; // Shift
//
//         void draw_box(renderer::ui_renderer& r, geometry::aabb2 box, float border, float radius, math::color32 background, math::color32 border_color)
//         {
//             const auto inner = geometry::aabb2(box.min.x + border, box.min.y + border, box.max.x - border, box.max.y - border);
//
//             r.rect(box, radius4(radius))
//                 .fill_color(background)
//                 .draw();
//
//             r.rect(box, radius4(radius))
//                 .cut_rect(inner, radius4(std::max(radius - border, 0.0f)))
//                 .fill_color(border_color)
//                 .draw();
//         }
//     } // namespace
//
//     drag_value_view::drag_value_view(core::string_view name)
//         : text_input_view(name)
//     {
//     }
//
//     void drag_value_view::set_value(double value) noexcept
//     {
//         m_dirty_value |= m_number.set(value);
//     }
//
//     double drag_value_view::value() const noexcept
//     {
//         return m_number.get();
//     }
//
//     void drag_value_view::set_range(double min, double max) noexcept
//     {
//         m_number.set_range(min, max);
//         m_dirty_value = true;
//     }
//
//     void drag_value_view::set_precision(int digits) noexcept
//     {
//         m_number.set_precision(digits);
//         m_dirty_value = true;
//     }
//
//     void drag_value_view::set_step(double step) noexcept
//     {
//         m_number.set_step(step);
//     }
//
//     void drag_value_view::set_speed(double speed) noexcept
//     {
//         m_speed = speed;
//     }
//
//     void drag_value_view::set_label(std::string_view label)
//     {
//         m_label = label;
//         m_dirty_label = true;
//     }
//
//     void drag_value_view::set_label_color(math::color32 color) noexcept
//     {
//         m_label_color = color;
//     }
//
//     void drag_value_view::set_font_size(float size) noexcept
//     {
//         text_input_view::set_font_size(size);
//         m_font_size = size;
//         m_style_revision = 0;
//     }
//
//     void drag_value_view::set_on_change(value_handler handler)
//     {
//         m_on_value_change = std::move(handler);
//     }
//
//     math::vec2 drag_value_view::measure(math::vec2 available_border_box_size) noexcept
//     {
//         TAV_UNUSED(available_border_box_size);
//
//         // The width does not depend on the value, so the layout does not jitter while dragging
//         return resolve_desired_size(math::vec2(m_default_width, m_line_height));
//     }
//
//     void drag_value_view::draw(ui_context& ctx, core::flags<visual_state> inherited)
//     {
//         if (!is_enabled()) {
//             m_editing = false;
//             m_dragging = false;
//         }
//
//         if (m_style_revision != ctx.style_revision()) {
//             const auto& s = ctx.style();
//
//             const float font_px = ctx.pt_to_px(m_font_size);
//             for (auto* t : {&m_label_text, &m_value_text}) {
//                 t->set_font(ctx.load_font(s.font_family));
//                 t->set_font_size(font_px);
//                 t->set_line_wrap_width(-1.0f);
//             }
//
//             m_line_height = std::ceil(font_px * 1.25f);
//             m_default_width = ctx.pt_to_px(70.0f);
//             m_drag_threshold = ctx.pt_to_px(3.0f);
//
//             m_style_revision = ctx.style_revision();
//             m_dirty_label = true;
//             m_dirty_value = true;
//         }
//
//         if (m_editing) {
//             text_input_view::draw(ctx, inherited);
//             return;
//         }
//
//         view::draw(ctx, inherited);
//
//         if (m_dirty_label) {
//             m_label_text.clear();
//             m_label_text.append_text(m_label);
//             m_dirty_label = false;
//         }
//
//         if (m_dirty_value) {
//             m_shown = m_number.format();
//             m_value_text.clear();
//             m_value_text.append_text(m_shown);
//             m_dirty_value = false;
//         }
//
//         bool is_hovered = ctx.is_hovered(this);
//
//         const auto& s = ctx.style();
//         const auto  st = make_widget_state(is_enabled(), m_dragging, is_hovered);
//         const auto& box = box_style();
//         const bool  focused = ctx.is_focused(this) && is_enabled();
//         auto&       r = ctx.ui_renderer();
//
//         draw_box(r, border_box(), s.border_width, s.radius, box.background.get(st), focused ? colors().focus_border : box.border.get(st));
//
//         const auto cb = content_box();
//         const auto cb_size = cb.size();
//         const auto text_color = is_enabled() ? colors().text : colors().text_disabled;
//
//         // x is the left edge of the text on the screen
//         const auto draw_line = [&](renderer::rich_text& text, geometry::aabb2 layout, float x, math::color32 color) {
//             const auto origin = math::vec2(
//                 std::floor(x - layout.min.x),
//                 std::floor(cb.min.y + (cb_size.y - layout.size().y) * 0.5f - layout.min.y)
//             );
//             draw_text(ctx, text, origin, color);
//         };
//
//         r.push_scissor_rect(cb);
//
//         const auto value_layout = m_value_text.layout();
//         const auto free_width = cb_size.x - value_layout.size().x;
//
//         if (m_label.empty()) {
//             draw_line(m_value_text, value_layout, cb.min.x + std::max(free_width * 0.5f, 0.0f), text_color);
//         } else {
//             draw_line(m_label_text, m_label_text.layout(), cb.min.x, is_enabled() ? m_label_color : colors().text_disabled);
//             draw_line(m_value_text, value_layout, cb.min.x + std::max(free_width, 0.0f), text_color);
//         }
//
//         r.pop_scissor_rect();
//     }
//
//     bool drag_value_view::on_mouse_down(const mouse_down_event_args& e)
//     {
//         if (m_editing) {
//             text_input_view::on_mouse_down(e);
//             return false;
//         }
//
//         if (!is_enabled() || e.button != mouse_button::primary) {
//             return false;
//         }
//
//         m_is_clicked = true;
//         m_dragging = false;
//         m_press_pos = e.pos;
//         return true;
//     }
//
//     bool drag_value_view::on_mouse_move(const mouse_move_event_args& e)
//     {
//         if (m_editing) {
//             text_input_view::on_mouse_move(e);
//             return false;
//         }
//
//         if (!m_is_clicked || !is_enabled()) {
//             return false;
//         }
//
//         const float x = e.pos.x; // adapt if needed
//
//         if (!m_dragging) {
//             if (std::abs(x - m_press_pos.x) < m_drag_threshold) {
//                 return false; // still a click
//             }
//             m_dragging = true;
//             m_drag_value = m_number.get();
//             m_last_x = m_press_pos.x;
//         }
//
//         const double factor = m_shift[0] || m_shift[1] ? k_fine_factor : 1.0;
//
//         // Clamped, so that reversing at a limit responds immediately
//         m_drag_value = m_number.clamp(m_drag_value + (x - m_last_x) * m_speed * factor);
//         m_last_x = x;
//
//         const bool snap = m_ctrl[0] || m_ctrl[1];
//         if (snap ? m_number.set_snapped(m_drag_value) : m_number.set_rounded(m_drag_value)) {
//             notify(); // must be last
//         }
//         return true;
//     }
//
//     bool drag_value_view::on_mouse_up(const mouse_up_event_args& e)
//     {
//         if (m_editing) {
//             text_input_view::on_mouse_up(e);
//             return false;
//         }
//
//         if (e.button != mouse_button::primary || !m_is_clicked) {
//             return false;
//         }
//
//         const bool was_dragging = m_dragging;
//         m_is_clicked = false;
//         m_dragging = false;
//
//         if (!was_dragging && is_enabled() && hit_test(e.pos)) {
//             begin_edit();
//         }
//         return true;
//     }
//
//     bool drag_value_view::on_key_down(const keyboard_key_down_event_args& e)
//     {
//         if (e.key == keyboard_key::k_lshift) {
//             m_shift[0] = true;
//         } else if (e.key == keyboard_key::k_rshift) {
//             m_shift[1] = true;
//         } else if (e.key == keyboard_key::k_lcontrol) {
//             m_ctrl[0] = true;
//         } else if (e.key == keyboard_key::k_rcontrol) {
//             m_ctrl[1] = true;
//         }
//
//         if (!is_enabled()) {
//             return false;
//         }
//
//         if (m_editing) {
//             if (e.key == keyboard_key::k_enter) {
//                 commit_edit();
//             } else if (e.key == keyboard_key::k_escape) {
//                 m_editing = false; // cancel
//             } else {
//                 text_input_view::on_key_down(e);
//             }
//             return false;
//         }
//
//         if (e.key == keyboard_key::k_enter) {
//             begin_edit();
//         } else if (e.key == keyboard_key::k_left || e.key == keyboard_key::k_right) {
//             const double direction = e.key == keyboard_key::k_left ? -1.0 : 1.0;
//             const double factor = m_shift[0] || m_shift[1] ? k_fine_factor : 1.0;
//
//             if (m_number.set_rounded(m_number.get() + direction * m_number.step() * factor)) {
//                 notify(); // must be last
//             }
//         }
//         return true;
//     }
//
//     bool drag_value_view::on_key_up(const keyboard_key_up_event_args& e)
//     {
//         if (e.key == keyboard_key::k_lshift) {
//             m_shift[0] = false;
//         } else if (e.key == keyboard_key::k_rshift) {
//             m_shift[1] = false;
//         } else if (e.key == keyboard_key::k_lcontrol) {
//             m_ctrl[0] = false;
//         } else if (e.key == keyboard_key::k_rcontrol) {
//             m_ctrl[1] = false;
//         }
//
//         if (m_editing) {
//             text_input_view::on_key_up(e);
//         }
//         return true;
//     }
//
//     bool drag_value_view::on_key_press(const key_press_event_args& e)
//     {
//         if (m_editing) {
//             text_input_view::on_key_press(e);
//         }
//         return true;
//     }
//
//     void drag_value_view::on_focus_lost()
//     {
//         text_input_view::on_focus_lost();
//
//         m_shift[0] = m_shift[1] = false;
//         m_ctrl[0] = m_ctrl[1] = false;
//         m_dragging = false;
//
//         if (m_editing) {
//             commit_edit(); // must be last
//         }
//     }
//
//     void drag_value_view::begin_edit()
//     {
//         m_edit_source = m_number.format();
//         set_text(m_edit_source);
//         select_all();
//         m_editing = true;
//     }
//
//     void drag_value_view::commit_edit()
//     {
//         m_editing = false;
//         m_dirty_value = true;
//
//         // An untouched text must not round the exact value
//         if (text() == m_edit_source) {
//             return;
//         }
//
//         // An invalid input keeps the previous value
//         if (const auto parsed = numeric_value::parse(text()); parsed && m_number.set_rounded(*parsed)) {
//             notify(); // must be last
//         }
//     }
//
//     void drag_value_view::notify()
//     {
//         m_dirty_value = true;
//
//         // Copy: the handler may replace itself or destroy the view
//         if (auto handler = m_on_value_change) {
//             handler(this, m_number.get());
//         }
//     }
//
// } // namespace tavros::ui
