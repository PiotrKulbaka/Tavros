// #pragma once
//
// #include <tavros/ui/widget.hpp>
//
// namespace tavros::ui
//{
//
//     enum class split_orientation : uint8
//     {
//         horizontal, // panes side by side, the divider is vertical
//         vertical,   // panes one above another, the divider is horizontal
//     };
//
//     /// What stays constant when the splitter is resized
//     enum class split_anchor : uint8
//     {
//         ratio,  // share of the first pane [0..1]
//         first,  // size of the first pane in points
//         second, // size of the second pane in points
//     };
//
//     /**
//      * @brief Container of two panes (the first two children) with a draggable divider.
//      * @details A hidden pane gives all the space to the other one. For more panes nest splitters.
//      */
//     class splitter_view : public widget
//     {
//     public:
//         splitter_view(core::string_view name, split_orientation orientation = split_orientation::horizontal);
//         ~splitter_view() noexcept override = default;
//
//         void set_orientation(split_orientation orientation) noexcept;
//
//         void set_ratio(float ratio) noexcept;
//         void set_first_size(float size_pt) noexcept;
//         void set_second_size(float size_pt) noexcept;
//
//         /// Limits of dragging, in points
//         void set_min_sizes(float first_pt, float second_pt) noexcept;
//
//         split_anchor anchor() const noexcept;
//
//         /// Ratio or size in points, depending on the anchor. Useful to save the layout.
//         float position() const noexcept;
//
//         math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
//         void       arrange(geometry::aabb2 border_box_bounds) noexcept override;
//         void       draw(ui_context& ctx, core::flags<visual_state> inherited) override;
//         bool       accepts_pointer() const noexcept override
//         {
//             return true;
//         }
//         bool on_mouse_down(const mouse_down_event_args& e) override;
//         bool on_mouse_move(const mouse_move_event_args& e) override;
//         bool on_mouse_up(const mouse_up_event_args& e) override;
//
//     private:
//         struct panes_t
//         {
//             view*           first = nullptr;  // nullptr if absent or hidden
//             view*           second = nullptr; // nullptr if absent or hidden
//             geometry::aabb2 first_area;
//             geometry::aabb2 second_area;
//             geometry::aabb2 handle;
//         };
//
//         panes_t compute_panes(geometry::aabb2 area) noexcept;
//         float   along(math::vec2 v) const noexcept;
//         float   clamp_first(float first, float available) const noexcept;
//         float   first_size(float total) const noexcept;
//         bool    handle_contains(math::vec2 pos) const noexcept;
//
//     private:
//         geometry::aabb2   m_handle; // empty when there is nothing to split
//         math::vec2        m_mouse_pos;
//         float             m_value = 0.5f;
//         float             m_min_first = 60.0f;  // pt
//         float             m_min_second = 60.0f; // pt
//         float             m_scale = 1.0f;       // px per pt
//         float             m_handle_size = 4.0f; // px
//         float             m_grab_offset = 0.0f; // px from the handle start to the cursor
//         uint32            m_style_revision = 0;
//         split_orientation m_orientation;
//         split_anchor      m_anchor = split_anchor::ratio;
//         bool              m_dragging = false;
//         bool              m_has_handle = false;
//         bool              m_is_clicked = false;
//     };
//
// } // namespace tavros::ui
