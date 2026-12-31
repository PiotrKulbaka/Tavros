#include <tavros/ui/widgets/feedback/progress_bar.hpp>

namespace tavros::ui
{

    progress_bar::progress_bar(orientation_axis orient)
        : m_orient(orient)
        , m_value(0.0f)
        , m_min(0.0f)
        , m_max(1.0f)
        , m_thickness(k_progress_bar_default_thickness)
    {
        update_geometry();
        set_vertical_alignment(alignment::stretch);
        set_horizontal_alignment(alignment::stretch);
        set_surface_role(surface_role::field);
    }

    void progress_bar::set_orientation(orientation_axis orient) noexcept
    {
        if (m_orient == orient) {
            return;
        }
        m_orient = orient;
        update_geometry();
    }

    orientation_axis progress_bar::orientation() const noexcept
    {
        return m_orient;
    }

    void progress_bar::set_thickness(float thickness) noexcept
    {
        if (m_thickness == thickness) {
            return;
        }
        m_thickness = thickness;
        update_geometry();
    }

    float progress_bar::thickness() const noexcept
    {
        return m_thickness;
    }


    void progress_bar::set_value(float value) noexcept
    {
        m_value = std::clamp(value, m_min, std::max(m_min, m_max));
    }

    float progress_bar::value() const noexcept
    {
        return m_value;
    }

    void progress_bar::set_range(float min_value, float max_value) noexcept
    {
        m_min = min_value;
        m_max = max_value;
        set_value(m_value);
    }

    float progress_bar::min_value() const noexcept
    {
        return m_min;
    }

    float progress_bar::max_value() const noexcept
    {
        return m_max;
    }

    float progress_bar::fraction() const noexcept
    {
        const float range = m_max - m_min;
        if (range <= 0.0f) {
            return 0.0f;
        }
        return std::clamp((m_value - m_min) / range, 0.0f, 1.0f);
    }

    void progress_bar::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state | visual_state_flags::round_background);

        const float f = fraction();
        if (f <= 0.0f) {
            return;
        }

        auto cb = content_box();
        if (m_orient == orientation_axis::horizontal) {
            cb.max.x = cb.min.x + cb.width() * f;
        } else {
            cb.max.y = cb.min.y + cb.height() * f;
        }

        const auto fill_visual_state = (state & ~k_role_mask) | visual_state_flags::round_background | visual_state_flags::fill;
        ctx.painter().draw_surface(ctx, cb, fill_visual_state);
    }

    void progress_bar::update_geometry() noexcept
    {
        if (m_orient == orientation_axis::horizontal) {
            set_size(math::vec2(0.0f, m_thickness));
        } else {
            set_size(math::vec2(m_thickness, 0.0f));
        }
        set_padding(2.0f);
    }

} // namespace tavros::ui
