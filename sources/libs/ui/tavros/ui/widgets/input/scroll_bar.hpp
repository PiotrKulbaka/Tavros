#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>

namespace tavros::ui
{

    /// @brief Scroll bar of a scrollable widget. Has no state of the scroll, reads it from the target.
    class scroll_bar : public panel
    {
    public:
        using scroll_handler = std::function<void(float offset)>;

        scroll_bar(orientation_axis orient = orientation_axis::horizontal);

        /// @brief Sets the direction of the bar.
        void set_orientation(orientation_axis orient) noexcept;

        /// @brief Returns the direction of the bar.
        orientation_axis orientation() const noexcept;

        /// @brief Sets the thickness of the line.
        void set_thickness(float thickness) noexcept;

        /// @brief Returns the thickness of the line.
        float thickness() const noexcept;

        /// @brief Sets the length of the visible area along the axis of the bar.
        void set_viewport_length(float length) noexcept;

        /// @brief Sets the full length of the content along the axis of the bar.
        void set_content_length(float length) noexcept;

        /// @brief Sets the current scroll offset. The handler is not called.
        void set_offset(float offset) noexcept;

        /// @brief Returns the current scroll offset.
        float offset() const noexcept;

        /// @brief Returns the biggest offset, zero if the content fits.
        float max_offset() const noexcept;

        /// @brief Sets the handler of the offset requested by the user.
        void set_scroll_handler(scroll_handler handler);

        /// @brief Returns the bounds of the thumb, an empty box if there is nothing to scroll.
        aabb2 thumb_bounds() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

        bool hit_test(math::vec2 pos) const noexcept override;

        bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& e) override;
        bool on_mouse_move(const mouse_move_event_args& e) override;
        bool on_mouse_up(const mouse_up_event_args& e) override;
        bool on_mouse_wheel(const mouse_wheel_event_args& e) override;
        void on_mouse_capture_lost(const mouse_capture_lost_event_args&) override;

    private:
        void  update_geometry() noexcept;
        aabb2 track_bounds() const noexcept;
        float along(math::vec2 v) const noexcept;
        bool  request_offset(float offset);

    private:
        orientation_axis m_orient;
        float            m_thickness;
        float            m_viewport_length = 0.0f;
        float            m_content_length = 0.0f;
        float            m_offset = 0.0f;
        float            m_grab = 0.0f; // Distance from the thumb start to the pointer
        bool             m_dragging = false;
        scroll_handler   m_handler;
    };

} // namespace tavros::ui
