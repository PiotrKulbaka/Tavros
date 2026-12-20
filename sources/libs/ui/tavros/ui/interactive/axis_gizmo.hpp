// #pragma once
//
// #include <tavros/ui/widget.hpp>
//
// namespace tavros::ui
//{
//
//     /// Order matters: even values are positive axes, value ^ 1 is the opposite axis
//     enum class gizmo_axis : uint8
//     {
//         pos_x,
//         neg_x,
//         pos_y,
//         neg_y,
//         pos_z,
//         neg_z,
//     };
//
//     /**
//      * @brief Camera orientation that looks at the pivot from the side of the axis.
//      * @note Camera space: +X forward, +Z up. World: Z is up.
//      */
//     math::quat axis_view_orientation(gizmo_axis axis) noexcept;
//
//     /// Blender-like navigation gizmo. Knows nothing about the camera.
//     class axis_gizmo_view : public widget
//     {
//     public:
//         using axis_click_handler = std::function<void(axis_gizmo_view*, gizmo_axis)>;
//         using orbit_handler = std::function<void(axis_gizmo_view*, math::vec2)>;
//
//         axis_gizmo_view(core::string_view name);
//         ~axis_gizmo_view() noexcept override = default;
//
//         /// Rotation part of the camera view matrix, set it every frame
//         void set_view_rotation(const math::mat3& rotation) noexcept;
//
//         void set_on_axis_click(axis_click_handler handler);
//
//         /// Receives mouse delta in pixels while the gizmo is dragged
//         void set_on_orbit(orbit_handler handler);
//
//         math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
//         void       draw(ui_context& ctx, core::flags<visual_state> inherited) override;
//         bool       hit_test(math::vec2 pos) const noexcept override;
//         bool       accepts_pointer() const noexcept override
//         {
//             return true;
//         }
//         bool on_mouse_down(const mouse_down_event_args& e) override;
//         bool on_mouse_move(const mouse_move_event_args& e) override;
//         bool on_mouse_delta_move(const mouse_delta_move_event_args& e) override;
//         bool on_mouse_up(const mouse_up_event_args& e) override;
//         bool on_mouse_click(const mouse_click_event_args& e) override;
//         void on_mouse_capture_lost(const mouse_capture_lost_event_args&) override;
//
//
//     private:
//         struct axis_end
//         {
//             gizmo_axis axis;
//             math::vec2 center;
//             float      depth;  // view space z: greater is closer to the viewer
//             float      radius; // px
//         };
//
//         math::vec2 center() const noexcept;
//         float      radius() const noexcept;
//
//         /// Sorted from the farthest to the nearest
//         std::array<axis_end, 6> compute_ends() const noexcept;
//
//         /// Index of the nearest axis end under the point, -1 if none
//         int pick(math::vec2 pos) const noexcept;
//
//     private:
//         axis_click_handler  m_on_axis_click;
//         orbit_handler       m_on_orbit;
//         renderer::rich_text m_text;
//         math::mat3          m_view_rotation;
//         math::vec2          m_mouse_pos;
//         math::vec2          m_press_pos;
//         math::vec2          m_drag_total;
//         float               m_default_size = 0.0f;   // px
//         float               m_drag_threshold = 0.0f; // px
//         uint32              m_style_revision = 0;
//         int                 m_pressed_axis = -1;     // gizmo_axis or -1
//         bool                m_dragging = false;
//         bool                m_is_clicked = false;
//     };
//
// } // namespace tavros::ui
