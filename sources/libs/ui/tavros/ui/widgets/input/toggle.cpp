#include <tavros/ui/widgets/input/toggle.hpp>

#include <algorithm>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_toggle_width = 36.0f;
        constexpr float k_toggle_height = 20.0f;
        constexpr float k_thumb_inset = 3.0f;     // between the track and the thumb
        constexpr float k_slide_duration = 0.12f; // seconds
    } // namespace

    toggle::toggle()
    {
        set_size(math::vec2(k_toggle_width, k_toggle_height));
        set_padding(k_thumb_inset);
    }

    void toggle::set_checked(bool checked)
    {
        if (m_checked == checked) {
            return;
        }

        m_checked = checked;
        if (m_on_toggled) {
            m_on_toggled(*this);
        }
    }

    bool toggle::is_checked() const noexcept
    {
        return m_checked;
    }

    void toggle::set_on_toggled(toggle_handler handler)
    {
        m_on_toggled = std::move(handler);
    }

    bool toggle::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    void toggle::on_update(update_context& ctx)
    {
        const float target = m_checked ? 1.0f : 0.0f;
        const float step = m_updated ? ctx.delta_time() / k_slide_duration : 1.0f;

        m_position = std::clamp(target, m_position - step, m_position + step);
        m_updated = true;
    }

    void toggle::on_draw(draw_context& ctx, visual_state state) const
    {
        const auto base = (state & ~k_role_mask);

        // Track: a field when off, filled with the accent color when on
        const auto track_role = m_checked ? visual_state_flags::fill : visual_state_flags::field;
        ctx.painter().draw_surface(ctx, bounds(), base | track_role);

        // Thumb: a circle that slides inside the track
        const auto  area = content_box();
        const float diameter = area.height();
        const float t = m_position * m_position * (3.0f - 2.0f * m_position); // ease in and out

        const auto min = math::vec2(area.min.x + (area.width() - diameter) * t, area.min.y);
        const auto thumb = aabb2(min, min + math::vec2(diameter, diameter));
        ctx.painter().draw_surface(ctx, thumb, base | visual_state_flags::control);

        widget::on_draw(ctx, state);
    }

    bool toggle::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool toggle::on_mouse_click(const mouse_click_event_args&)
    {
        set_checked(!m_checked);
        return true;
    }

} // namespace tavros::ui