// #include <tavros/ui/interactive/tree_view.hpp>
// #include <tavros/ui/visual/text_draw.hpp>
//
// namespace tavros::ui
//{
//
//     namespace
//     {
//         constexpr float k_double_click_time = 0.4f; // s
//         constexpr float k_wheel_notch = 120.0f;     // wheel delta of one notch
//         constexpr float k_rows_per_notch = 3.0f;
//
//         float wheel_notches(const mouse_wheel_event_args& e) noexcept
//         {
//             return e.wheel_delta.y / k_wheel_notch; // positive: away from the user
//         }
//
//         // Adapt to your resource manager: the only place that loads textures
//         std::optional<renderer::texture_ref> load_icon(ui_context& ctx, const std::string& path)
//         {
//             auto* rm = &*ctx.render_system().resource_manager();
//             auto  texture = rm->load_texture(path);
//             return texture;
//         }
//     } // namespace
//
//     tree_view::tree_view(core::string_view name)
//         : view(name)
//     {
//     }
//
//     tree_model& tree_view::model() noexcept
//     {
//         return m_model;
//     }
//
//     void tree_view::set_icon(tree_icon_id id, std::string_view path)
//     {
//         m_icons[id] = {std::string(path), std::nullopt, true};
//     }
//
//     void tree_view::select(tree_node& node) noexcept
//     {
//         for (auto* parent = node.parent(); parent != nullptr; parent = parent->parent()) {
//             parent->set_expanded(true);
//         }
//
//         m_selected = node.id();
//         m_reveal = true;
//     }
//
//     void tree_view::clear_selection() noexcept
//     {
//         m_selected = 0;
//     }
//
//     tree_node* tree_view::selected() noexcept
//     {
//         return m_selected != 0 ? m_model.find(m_selected) : nullptr;
//     }
//
//     void tree_view::set_colors(const tree_view_colors& colors) noexcept
//     {
//         m_colors = colors;
//     }
//
//     void tree_view::set_font_size(float size) noexcept
//     {
//         m_font_size = size;
//         m_style_revision = 0;
//     }
//
//     void tree_view::set_on_select(node_handler handler)
//     {
//         m_on_select = std::move(handler);
//     }
//
//     void tree_view::set_on_expand(node_handler handler)
//     {
//         m_on_expand = std::move(handler);
//     }
//
//     void tree_view::set_on_activate(node_handler handler)
//     {
//         m_on_activate = std::move(handler);
//     }
//
//     math::vec2 tree_view::measure(math::vec2 available_border_box_size) noexcept
//     {
//         TAV_UNUSED(available_border_box_size);
//
//         // The size does not depend on the content, the content is scrolled
//         return resolve_desired_size(m_default_size);
//     }
//
//     void tree_view::draw(ui_context& ctx, core::flags<visual_state> inherited)
//     {
//         m_since_click += ctx.delta_time();
//         if (m_style_revision != ctx.style_revision()) {
//             const auto& s = ctx.style();
//
//             const float font_px = ctx.pt_to_px(m_font_size);
//             m_text.set_font(ctx.load_font(s.font_family));
//             m_text.set_font_size(font_px);
//             m_text.set_line_wrap_width(-1.0f);
//
//             m_icon_size = std::round(ctx.pt_to_px(12.0f));
//             m_row_height = std::ceil(std::max(font_px * 1.25f, m_icon_size) + ctx.pt_to_px(3.0f));
//             m_indent = std::round(ctx.pt_to_px(12.0f));
//             m_spacing = std::round(ctx.pt_to_px(3.0f));
//             m_line_width = std::max(1.0f, ctx.pt_to_px(1.0f));
//             m_default_size = math::vec2(ctx.pt_to_px(180.0f), ctx.pt_to_px(240.0f));
//
//             m_style_revision = ctx.style_revision();
//         }
//
//         for (auto& [id, icon] : m_icons) {
//             if (icon.dirty) {
//                 icon.texture = load_icon(ctx, icon.path);
//                 icon.dirty = false;
//             }
//         }
//
//         ensure_rows();
//
//         view::draw(ctx, inherited);
//
//         ensure_rows();
//         if (m_reveal) {
//             scroll_to_selected();
//             m_reveal = false;
//         }
//         clamp_scroll(); // the size of the view could change
//
//         auto& r = ctx.ui_renderer();
//
//         r.rect(border_box())
//             .fill_color(m_colors.background)
//             .draw();
//
//         if (m_row_height <= 0.0f) {
//             return;
//         }
//
//         bool is_hovered = ctx.is_hovered(this);
//
//         const auto cb = content_box();
//         const auto cb_size = cb.size();
//         const int  hovered = is_hovered && is_enabled() ? row_at(m_mouse_pos) : -1;
//         const auto text_color = is_enabled() ? m_colors.text : m_colors.text_disabled;
//
//         r.push_scissor_rect(cb);
//
//         // Only the visible rows are drawn
//         const int first = static_cast<int>(m_scroll / m_row_height);
//         const int last = static_cast<int>((m_scroll + cb_size.y) / m_row_height) + 1;
//         const int count = static_cast<int>(m_rows.size());
//
//         for (int i = std::max(first, 0); i < std::min(last, count); ++i) {
//             const auto& node = *m_rows[i].node;
//             const float top = std::floor(cb.min.y + i * m_row_height - m_scroll);
//             const float center_y = std::floor(top + m_row_height * 0.5f);
//             float       x = cb.min.x + m_rows[i].depth * m_indent;
//
//             // Background
//             const bool is_selected = node.id() == m_selected;
//             if (is_selected || i == hovered) {
//                 const auto color = !is_selected         ? m_colors.row_hovered
//                                  : ctx.is_focused(this) ? m_colors.row_selected
//                                                         : m_colors.row_selected_inactive;
//
//                 r.rect(geometry::aabb2(cb.min.x, top, cb.max.x, top + m_row_height))
//                     .fill_color(color)
//                     .draw();
//             }
//
//             // Expander
//             if (node.is_expandable()) {
//                 const auto  c = math::vec2(x + m_indent * 0.5f, center_y);
//                 const float h = m_icon_size * 0.25f;
//                 const bool  open = node.is_expanded();
//
//                 const auto a = open ? c + math::vec2(-h, -h * 0.5f) : c + math::vec2(-h * 0.5f, -h);
//                 const auto b = open ? c + math::vec2(0.0f, h * 0.5f) : c + math::vec2(h * 0.5f, 0.0f);
//                 const auto d = open ? c + math::vec2(h, -h * 0.5f) : c + math::vec2(-h * 0.5f, h);
//
//                 r.line(a, b, m_line_width).fill_color(m_colors.arrow).draw();
//                 r.line(b, d, m_line_width).fill_color(m_colors.arrow).draw();
//             }
//             x += m_indent;
//
//             // Icon
//             const auto icon_id = node.is_expanded() && node.expanded_icon != 0 ? node.expanded_icon : node.icon;
//             if (icon_id != 0) {
//                 if (const auto it = m_icons.find(icon_id); it != m_icons.end() && it->second.texture) {
//                     const float y = std::floor(center_y - m_icon_size * 0.5f);
//                     const auto  bounds = geometry::aabb2(x, y, x + m_icon_size, y + m_icon_size);
//
//
//                     auto tex = *it->second.texture;
//
//                     if (tex.is_ready()) {
//                         r.quad(bounds)
//                             .fill_color(0xFFFFFFFF)
//                             .sprite(bounds, tex->gpu_texture(), math::vec4(0.0f, 0.0f, 512.0f, 512.0f))
//                             .draw();
//                     }
//                 }
//                 x += m_icon_size + m_spacing;
//             }
//
//             // Text
//             m_text.clear();
//             m_text.append_text(node.text);
//             const auto layout = m_text.layout();
//             const auto origin = math::vec2(
//                 std::floor(x - layout.min.x),
//                 std::floor(top + (m_row_height - layout.size().y) * 0.5f - layout.min.y)
//             );
//             draw_text(ctx, m_text, origin, text_color);
//         }
//
//         // Scroll position indicator
//         const float total = count * m_row_height;
//         if (total > cb_size.y && cb_size.y > 0.0f) {
//             const float height = std::max(cb_size.y * cb_size.y / total, m_indent);
//             const float y = cb.min.y + (cb_size.y - height) * (m_scroll / (total - cb_size.y));
//             const float width = m_spacing;
//
//             r.rect(geometry::aabb2(cb.max.x - width, y, cb.max.x, y + height), radius4(width * 0.5f))
//                 .fill_color(m_colors.scrollbar)
//                 .draw();
//         }
//
//         r.pop_scissor_rect();
//     }
//
//     bool tree_view::on_mouse_down(const mouse_down_event_args& e)
//     {
//         if (!is_enabled() || e.button != mouse_button::primary) {
//             return false;
//         }
//
//         ensure_rows();
//
//         const auto pos = e.pos;
//         const int  index = row_at(pos);
//         if (index < 0) {
//             return false;
//         }
//
//         auto&       node = *m_rows[index].node;
//         const float arrow_x = content_box().min.x + m_rows[index].depth * m_indent;
//
//         if (node.is_expandable() && pos.x >= arrow_x && pos.x < arrow_x + m_indent) {
//             m_clicked = 0;
//             toggle(node); // must be last
//             return false;
//         }
//
//         const auto id = node.id();
//         const bool double_click = id == m_clicked && m_since_click < k_double_click_time;
//
//         m_clicked = double_click ? 0 : id;
//         m_since_click = 0.0f;
//
//         select_by_user(node);
//
//         // The handler could have removed the node, so it is searched again
//         if (double_click) {
//             if (auto* target = m_model.find(id); target && target->is_expandable()) {
//                 toggle(*target);
//             }
//             activate(id);
//         }
//         return true;
//     }
//
//     bool tree_view::on_mouse_move(const mouse_move_event_args& e)
//     {
//         m_mouse_pos = e.pos;
//         return true;
//     }
//
//     bool tree_view::on_mouse_wheel(const mouse_wheel_event_args& e)
//     {
//         ensure_rows();
//         m_reveal = false; // manual scrolling wins over a pending jump to the selection
//         m_scroll -= wheel_notches(e) * k_rows_per_notch * m_row_height;
//         clamp_scroll();
//         return true;
//     }
//
//     bool tree_view::on_key_down(const keyboard_key_down_event_args& e)
//     {
//         if (!is_enabled()) {
//             return false;
//         }
//
//         ensure_rows();
//         if (m_rows.empty()) {
//             return false;
//         }
//
//         const int count = static_cast<int>(m_rows.size());
//         const int index = selected_row();
//         auto*     node = index >= 0 ? m_rows[index].node : nullptr;
//
//         const auto go = [&](int to) {
//             select_by_user(*m_rows[std::clamp(to, 0, count - 1)].node);
//         };
//
//         switch (e.key) {
//         case keyboard_key::k_up:
//             go(index - 1);
//             break;
//         case keyboard_key::k_down:
//             go(index + 1);
//             break;
//         case keyboard_key::k_home:
//             go(0);
//             break;
//         case keyboard_key::k_end:
//             go(count - 1);
//             break;
//         case keyboard_key::k_right:
//             if (node && node->is_expandable() && !node->is_expanded()) {
//                 toggle(*node);
//             } else if (node && !node->children().empty()) {
//                 go(index + 1); // the first child
//             }
//             break;
//         case keyboard_key::k_left:
//             if (node && node->is_expandable() && node->is_expanded()) {
//                 toggle(*node);
//             } else if (node && node->parent() != &m_model.root()) {
//                 select_by_user(*node->parent());
//             }
//             break;
//         case keyboard_key::k_enter:
//             if (node) {
//                 activate(node->id());
//             }
//             break;
//         default:
//             break;
//         }
//         return true;
//     }
//
//     bool tree_view::accepts_focus() const noexcept
//     {
//         return true;
//     }
//
//     void tree_view::ensure_rows()
//     {
//         if (m_rows_revision == m_model.revision()) {
//             return;
//         }
//
//         m_rows.clear();
//         append_rows(m_model.root(), 0);
//         m_rows_revision = m_model.revision();
//     }
//
//     void tree_view::append_rows(tree_node& node, int depth)
//     {
//         for (const auto& child : node.children()) {
//             m_rows.push_back({child.get(), depth});
//
//             if (child->is_expanded()) {
//                 append_rows(*child, depth + 1);
//             }
//         }
//     }
//
//     void tree_view::clamp_scroll() noexcept
//     {
//         const float total = m_rows.size() * m_row_height;
//         const float max_scroll = std::max(total - content_box().size().y, 0.0f);
//
//         m_scroll = std::floor(std::clamp(m_scroll, 0.0f, max_scroll));
//     }
//
//     void tree_view::scroll_to_selected() noexcept
//     {
//         const int index = selected_row();
//         if (index < 0) {
//             return;
//         }
//
//         const float top = index * m_row_height;
//         const float height = content_box().size().y;
//
//         if (top + m_row_height - m_scroll > height) {
//             m_scroll = std::ceil(top + m_row_height - height);
//         }
//         if (top < m_scroll) {
//             m_scroll = top;
//         }
//     }
//
//     int tree_view::row_at(math::vec2 pos) const noexcept
//     {
//         const auto cb = content_box();
//         if (m_row_height <= 0.0f || pos.x < cb.min.x || pos.x >= cb.max.x || pos.y < cb.min.y || pos.y >= cb.max.y) {
//             return -1;
//         }
//
//         const int index = static_cast<int>((pos.y - cb.min.y + m_scroll) / m_row_height);
//         return index < static_cast<int>(m_rows.size()) ? index : -1;
//     }
//
//     int tree_view::selected_row() const noexcept
//     {
//         for (size_t i = 0; i < m_rows.size(); ++i) {
//             if (m_rows[i].node->id() == m_selected) {
//                 return static_cast<int>(i);
//             }
//         }
//         return -1;
//     }
//
//     void tree_view::select_by_user(tree_node& node)
//     {
//         m_reveal = true;
//
//         if (m_selected == node.id()) {
//             return;
//         }
//
//         m_selected = node.id();
//         call(m_on_select, node);
//     }
//
//     void tree_view::toggle(tree_node& node)
//     {
//         const bool expand = !node.is_expanded();
//         node.set_expanded(expand);
//
//         if (expand) {
//             call(m_on_expand, node);
//             return;
//         }
//
//         // A selection hidden by collapsing moves to the collapsed node
//         auto* current = selected();
//         for (auto* p = current ? current->parent() : nullptr; p != nullptr; p = p->parent()) {
//             if (p == &node) {
//                 select_by_user(node);
//                 break;
//             }
//         }
//     }
//
//     void tree_view::activate(uint64_t id)
//     {
//         if (auto* node = m_model.find(id)) {
//             call(m_on_activate, *node);
//         }
//     }
//
//     void tree_view::call(const node_handler& handler, tree_node& node)
//     {
//         // Copy: the handler may replace itself
//         if (auto copy = handler) {
//             copy(this, node);
//         }
//     }
//
// } // namespace tavros::ui
