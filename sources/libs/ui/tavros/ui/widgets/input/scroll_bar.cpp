#include <tavros/ui/widgets/input/scroll_bar.hpp>

#include <tavros/ui/utils/to_string.hpp>
#include <algorithm>
#include <cmath>
#include <utility>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_scroll_bar_wheel_step = 40.0f;
    } // namespace

    scroll_bar::scroll_bar(orientation_axis orient)
        : m_orient(orient)
        , m_thickness(k_scroll_bar_default_thickness)
    {
        set_padding(0.0f);
        update_geometry();
        set_vertical_alignment(alignment::stretch);
        set_horizontal_alignment(alignment::stretch);
        set_surface_role(surface_role::field);
    }

    void scroll_bar::set_orientation(orientation_axis orient) noexcept
    {
        if (m_orient == orient) {
            return;
        }
        m_orient = orient;
        update_geometry();
    }

    orientation_axis scroll_bar::orientation() const noexcept
    {
        return m_orient;
    }

    void scroll_bar::set_thickness(float thickness) noexcept
    {
        if (m_thickness == thickness) {
            return;
        }
        m_thickness = thickness;
        update_geometry();
    }

    float scroll_bar::thickness() const noexcept
    {
        return m_thickness;
    }

    void scroll_bar::set_viewport_length(float length) noexcept
    {
        m_viewport_length = std::max(length, 0.0f);
    }

    void scroll_bar::set_content_length(float length) noexcept
    {
        m_content_length = std::max(length, 0.0f);
    }

    void scroll_bar::set_offset(float offset) noexcept
    {
        // Not clamped here: the order of the three setters does not matter
        m_offset = offset;
    }

    float scroll_bar::offset() const noexcept
    {
        return m_offset;
    }

    float scroll_bar::max_offset() const noexcept
    {
        return std::max(m_content_length - m_viewport_length, 0.0f);
    }

    void scroll_bar::set_scroll_handler(scroll_handler handler)
    {
        m_handler = std::move(handler);
    }

    aabb2 scroll_bar::thumb_bounds() const noexcept
    {
        const float max = max_offset();
        if (max <= 0.0f || bounds().is_empty()) {
            return {bounds().min, bounds().min};
        }

        auto        thumb = track_bounds();
        const float track = along(thumb.size());
        const float min_length = std::min(m_thickness, track);
        const float length = std::clamp(track * m_viewport_length / m_content_length, min_length, track);
        const float shift = (track - length) * std::clamp(m_offset / max, 0.0f, 1.0f);

        if (m_orient == orientation_axis::horizontal) {
            thumb.min.x += shift;
            thumb.max.x = thumb.min.x + length;
        } else {
            thumb.min.y += shift;
            thumb.max.y = thumb.min.y + length;
        }
        return thumb;
    }

    void scroll_bar::on_draw(draw_context& ctx, visual_state state) const
    {
        if (bounds().is_empty()) {
            return;
        }

        panel::on_draw(ctx, state | visual_state_flags::no_border);

        const auto thumb = thumb_bounds();
        if (!thumb.is_empty()) {
            const auto thumb_state = (state & ~k_role_mask) | visual_state_flags::round | visual_state_flags::fill;
            ctx.painter().draw_surface(ctx, thumb, thumb_state);
        }

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            // clang-format off
            ctx.overlay().header("Scroll bar:").ln()
                .label("orient:").val_enum(to_string(m_orient)).ln()
                .label("viewport:").text("length: ").val(m_viewport_length)
                    .text("; content length: ").val(m_content_length)
                    .text("; scroll offset: ").val(m_offset).ln(2);
            // clang-format on
        }
    }

    bool scroll_bar::hit_test(math::vec2 pos) const noexcept
    {
        return !bounds().is_empty() && panel::hit_test(pos);
    }

    bool scroll_bar::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer || capability == widget_capability::wheel;
    }

    bool scroll_bar::on_mouse_down(const mouse_down_event_args& e)
    {
        const auto thumb = thumb_bounds();
        if (e.button != mouse_button::primary || thumb.is_empty()) {
            return true; // the press does not go through the bar
        }

        const float pos = along(e.pos);
        if (pos < along(thumb.min)) {
            request_offset(m_offset - m_viewport_length); // track before the thumb
        } else if (pos > along(thumb.max)) {
            request_offset(m_offset + m_viewport_length); // track after the thumb
        } else {
            m_dragging = true;
            m_grab = pos - along(thumb.min);
        }
        return true;
    }

    bool scroll_bar::on_mouse_move(const mouse_move_event_args& e)
    {
        if (!m_dragging) {
            return false;
        }

        const auto  track = track_bounds();
        const float travel = along(track.size()) - along(thumb_bounds().size());
        if (travel > 0.0f) {
            const float t = (along(e.pos) - m_grab - along(track.min)) / travel;
            request_offset(t * max_offset());
        }
        return true;
    }

    bool scroll_bar::on_mouse_up(const mouse_up_event_args& e)
    {
        if (e.button == mouse_button::primary) {
            m_dragging = false;
        }
        return true;
    }

    bool scroll_bar::on_mouse_wheel(const mouse_wheel_event_args& e)
    {
        return request_offset(m_offset - e.wheel_delta.y);
    }

    void scroll_bar::on_mouse_capture_lost(const mouse_capture_lost_event_args&)
    {
        m_dragging = false;
    }

    void scroll_bar::update_geometry() noexcept
    {
        if (m_orient == orientation_axis::horizontal) {
            set_size(math::vec2(0.0f, m_thickness));
        } else {
            set_size(math::vec2(m_thickness, 0.0f));
        }
    }

    aabb2 scroll_bar::track_bounds() const noexcept
    {
        return bounds().shrinked(1.0f);
    }

    float scroll_bar::along(math::vec2 v) const noexcept
    {
        return m_orient == orientation_axis::horizontal ? v.x : v.y;
    }

    bool scroll_bar::request_offset(float offset)
    {
        offset = std::clamp(offset, 0.0f, max_offset());
        if (!m_handler || std::abs(offset - m_offset) < 0.01f) {
            return false;
        }
        m_handler(offset);
        return true;
    }

} // namespace tavros::ui
