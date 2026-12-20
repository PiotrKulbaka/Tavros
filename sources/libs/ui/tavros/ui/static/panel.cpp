#include <tavros/ui/static/panel.hpp>

#include <algorithm>

namespace tavros::ui
{

    panel::panel()
        : m_background_color(math::colors::k_transparent)
        , m_border_color(math::colors::k_black)
        , m_border_radius(0.0f)
    {
    }

    panel::~panel() noexcept
    {
    }

    void panel::set_background_color(math::color32 color) noexcept
    {
        m_background_color = color;
    }

    math::color32 panel::background_color() const noexcept
    {
        return m_background_color;
    }

    void panel::set_border_color(math::color32 color) noexcept
    {
        m_border_color = color;
    }

    math::color32 panel::border_color() const noexcept
    {
        return m_border_color;
    }

    void panel::set_border(thickness4 thickness) noexcept
    {
        m_border = thickness;
    }

    thickness4 panel::border() const noexcept
    {
        return m_border;
    }

    void panel::set_border_radius(const radius4& radius) noexcept
    {
        m_border_radius = radius;
    }

    radius4 panel::border_radius() const noexcept
    {
        return m_border_radius;
    }

    void panel::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        if (!border().is_zero()) {
            const auto inner_radius = geometry::to_inner_radius(m_border_radius, m_border);
            if (!m_background_color.is_transparent()) {
                ctx.ui_renderer().rect(bounds(), m_border_radius).fill_color(m_background_color).draw();
            }
            if (!m_border_color.is_transparent()) {
                ctx.ui_renderer().rect(bounds(), m_border_radius).fill_color(m_border_color).cut_rect(bounds().shrinked(border()), inner_radius).draw();
            }
        } else {
            if (!m_background_color.is_transparent()) {
                ctx.ui_renderer().rect(bounds(), m_border_radius).fill_color(m_background_color).draw();
            }
        }

        widget::draw(ctx, state);

        if (state.has_flag(visual_state::debug_show_info)) {
            ctx.overlay().header("Panel").ln().label("Border radius:").val(m_border_radius).ln(2);
        }
    }

} // namespace tavros::ui
