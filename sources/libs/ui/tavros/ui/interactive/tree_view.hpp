// #pragma once
//
//// Same includes as in checkbox.hpp, plus <string>, <vector>, <unordered_map>, <optional>
// #include <tavros/ui/widget.hpp>
// #include <tavros/ui/interactive/tree_model.hpp>
// #include <tavros/renderer/resource_manager.hpp>
//
// namespace tavros::ui
//{
//
//     struct tree_view_colors
//     {
//         math::color32 background = 0xFF221F1E;
//         math::color32 row_hovered = 0xFF3D3735;
//         math::color32 row_selected = 0xFF6E432E;
//         math::color32 row_selected_inactive = 0xFF4B3F3A;
//         math::color32 text = 0xFFE5E1DF;
//         math::color32 text_disabled = 0xFF7A736F;
//         math::color32 arrow = 0xFFA8A09D;
//         math::color32 scrollbar = 0x60FFFFFF;
//     };
//
//     /**
//      * @brief Tree of items with icons, selection and vertical scrolling.
//      * @note Handlers may change the model, but must not destroy the view.
//      */
//     class tree_view : public widget
//     {
//     public:
//         using node_handler = std::function<void(tree_view*, tree_node&)>;
//
//         tree_view(core::string_view name);
//         ~tree_view() noexcept override = default;
//
//         tree_model& model() noexcept;
//
//         /// The texture is loaded on the next resolve
//         void set_icon(tree_icon_id id, std::string_view path);
//
//         /// Selects the node and scrolls to it, does not invoke handlers
//         void       select(tree_node& node) noexcept;
//         void       clear_selection() noexcept;
//         tree_node* selected() noexcept;
//
//         void set_colors(const tree_view_colors& colors) noexcept;
//         void set_font_size(float size) noexcept;
//
//         /// The user has selected another node
//         void set_on_select(node_handler handler);
//
//         /// The user has expanded a node: the place to add its children on demand
//         void set_on_expand(node_handler handler);
//
//         /// Double click or Enter
//         void set_on_activate(node_handler handler);
//
//         math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
//         void       draw(ui_context& ctx, core::flags<visual_state> inherited) override;
//         bool       accepts_pointer() const noexcept override
//         {
//             return true;
//         }
//         bool on_mouse_down(const mouse_down_event_args& e) override;
//         bool on_mouse_move(const mouse_move_event_args& e) override;
//         bool on_mouse_wheel(const mouse_wheel_event_args& e) override;
//         bool on_key_down(const keyboard_key_down_event_args& e) override;
//
//         bool accepts_focus() const noexcept override;
//
//     private:
//         struct row_t
//         {
//             tree_node* node;
//             int        depth;
//         };
//
//         struct icon_t
//         {
//             std::string                          path;
//             std::optional<renderer::texture_ref> texture;
//             bool                                 dirty = true;
//         };
//
//         void ensure_rows();
//         void append_rows(tree_node& node, int depth);
//         void clamp_scroll() noexcept;
//         void scroll_to_selected() noexcept;
//         int  row_at(math::vec2 pos) const noexcept;
//         int  selected_row() const noexcept;
//         void select_by_user(tree_node& node);
//         void toggle(tree_node& node);
//         void activate(uint64_t id);
//         void call(const node_handler& handler, tree_node& node);
//
//     private:
//         tree_model                               m_model;
//         std::vector<row_t>                       m_rows; // visible rows, valid for m_rows_revision
//         std::unordered_map<tree_icon_id, icon_t> m_icons;
//         renderer::rich_text                      m_text;
//         tree_view_colors                         m_colors;
//         node_handler                             m_on_select;
//         node_handler                             m_on_expand;
//         node_handler                             m_on_activate;
//         math::vec2                               m_mouse_pos;
//         uint64_t                                 m_rows_revision = 0;
//         uint64_t                                 m_selected = 0;          // node id, 0: none
//         uint64_t                                 m_clicked = 0;           // node id of the last click
//         float                                    m_font_size = 12.0f;     // pt
//         float                                    m_row_height = 0.0f;     // px
//         float                                    m_indent = 0.0f;         // px
//         float                                    m_icon_size = 0.0f;      // px
//         float                                    m_spacing = 0.0f;        // px
//         float                                    m_line_width = 1.0f;     // px
//         math::vec2                               m_default_size;
//         float                                    m_scroll = 0.0f;         // px
//         float                                    m_since_click = 1000.0f; // s
//         uint32                                   m_style_revision = 0;
//         bool                                     m_reveal = false;        // scroll to the selection
//     };
//
// } // namespace tavros::ui
