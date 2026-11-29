#include <tavros/ui/button/checkbox.hpp>

#include <tavros/ui/visual/text_draw.hpp>

namespace tavros::ui
{

    namespace
    {
        bool is_primary_button(const mouse_button_event_args& e) noexcept
        {
            return e.button == mouse_button::left;
        }

        bool is_activation_key(const keyboard_key_event_args& e) noexcept
        {
            return e.key == keyboard_key::k_enter || e.key == keyboard_key::k_space;
        }

        base_style unchecked_box_style() noexcept
        {
            return {
                .background = {.normal = 0xFF1D1B1A, .hovered = 0xFF2A2725, .pressed = 0xFF36322F, .disabled = 0xFF2A2726},
                .border = {.normal = 0xFF625752, .hovered = 0xFF796C66, .pressed = 0xFF534A45, .disabled = 0xFF443E3B},
                .outer_shadow = {.normal = 0x00000000, .hovered = 0x00000000, .pressed = 0x00000000, .disabled = 0x00000000},
                .inner_shadow = {.normal = 0x40000000, .hovered = 0x30000000, .pressed = 0x50000000, .disabled = 0x00000000},
                .inner_shadow_radius = 2.0f,
                .inner_shadow_bias = 1.0f,
                .outer_shadow_radius = 0.0f,
                .outer_shadow_bias = 0.0f
            };
        }

        base_style checked_box_style() noexcept
        {
            auto s = unchecked_box_style();
            s.background = {.normal = 0xFFF07435, .hovered = 0xFFF6864C, .pressed = 0xFFCB5F2A, .disabled = 0xFF633F2E};
            s.border = {.normal = 0xFFF5905A, .hovered = 0xFFFAA678, .pressed = 0xFFB35222, .disabled = 0xFF6A4838};
            s.inner_shadow_radius = 0.0f;
            return s;
        }

        // If you already have a function that draws base_style, use it instead
        void draw_box(renderer::ui_renderer& r, geometry::aabb2 box, float border, float radius, const base_style& s, widget_state st)
        {
            const auto inner = geometry::aabb2(box.min.x + border, box.min.y + border, box.max.x - border, box.max.y - border);
            const auto outer_radius = radius4(radius);
            const auto inner_radius = radius4(std::max(radius - border, 0.0f));

            if (s.outer_shadow_radius > 0.0f) {
                r.rect(box, outer_radius)
                    .cut_rect(box, outer_radius)
                    .shadow(s.outer_shadow_bias, s.outer_shadow_radius)
                    .fill_color(s.outer_shadow.get(st))
                    .draw();
            }

            r.rect(box, outer_radius)
                .fill_color(s.background.get(st))
                .draw();

            if (s.inner_shadow_radius > 0.0f) {
                r.rect(inner, inner_radius)
                    .cut_rect(inner, inner_radius)
                    .cut_shadow(s.inner_shadow_bias, s.inner_shadow_radius)
                    .fill_color(s.inner_shadow.get(st))
                    .draw();
            }

            r.rect(box, outer_radius)
                .cut_rect(inner, inner_radius)
                .fill_color(s.border.get(st))
                .draw();
        }
    } // namespace

    checkbox_view::checkbox_view(core::string_view name)
        : view(name)
        , m_box_unchecked(unchecked_box_style())
        , m_box_checked(checked_box_style())
    {
        set_focusable(true);
        set_text(name);
        set_clickable(true);
    }

    void checkbox_view::set_text(std::string_view str)
    {
        m_str = str;
        m_dirty_text = true;
    }

    core::string_view checkbox_view::text() const noexcept
    {
        return m_str;
    }

    void checkbox_view::set_checked(bool checked) noexcept
    {
        m_checked = checked;
    }

    bool checkbox_view::is_checked() const noexcept
    {
        return m_checked;
    }

    void checkbox_view::set_on_change(change_handler handler)
    {
        m_on_change = std::move(handler);
    }

    void checkbox_view::set_font_size(float size) noexcept
    {
        m_font_size = size;
        m_style_revision = 0; // font and box size are applied together with metrics
    }

    void checkbox_view::set_box_style(const base_style& unchecked, const base_style& checked) noexcept
    {
        m_box_unchecked = unchecked;
        m_box_checked = checked;
    }

    void checkbox_view::resolve(ui_context& ctx)
    {
        if (m_style_revision != ctx.style_revision()) {
            const auto& s = ctx.style();

            set_padding(thickness4(s.padding_y, s.padding_y, s.padding_y, s.padding_y));
            set_border(thickness4(0.0f, 0.0f, 0.0f, 0.0f));
            set_border_radius(radius4(s.radius));
            set_min_size(math::vec2(0.0f, s.control_height));

            auto* rm = &*ctx.render_system().resource_manager();
            auto  fnt = s.font_family.empty() ? rm->default_font() : rm->load_font(s.font_family);
            if (fnt.is_failed()) {
                rm->release_font(fnt);
                fnt = rm->default_font();
            }
            m_text.set_font(fnt);
            m_text.set_font_size(ctx.pt_to_px(m_font_size));

            // The box follows the font size, so it scales with DPI
            m_box_size = std::round(ctx.pt_to_px(m_font_size));
            m_spacing = s.spacing;

            m_style_revision = ctx.style_revision();
        }

        if (m_dirty_text) {
            m_text.clear();
            m_text.append_text(m_str);
            m_dirty_text = false;
        }

        if (!is_enabled()) {
            m_key_pressed = false;
        }

        view::resolve(ctx);
    }

    math::vec2 checkbox_view::measure(math::vec2 available_border_box_size) noexcept
    {
        TAV_UNUSED(available_border_box_size);

        m_text.set_line_wrap_width(-1.0f);
        m_text_layout = m_text.layout();

        const auto text_size = m_text_layout.size();
        const auto label_width = m_str.empty() ? 0.0f : m_spacing + text_size.x;

        return resolve_desired_size(math::vec2(m_box_size + label_width, std::max(m_box_size, text_size.y)));
    }

    void checkbox_view::draw(ui_context& ctx)
    {
        if (!is_visible()) {
            return;
        }

        view::draw(ctx);

        const auto& s = ctx.style();
        const bool  pressed = m_key_pressed || (is_clicked() && m_is_entered);
        const auto  st = make_widget_state(is_enabled(), pressed, m_is_entered);
        auto&       r = ctx.ui_renderer();

        const auto cb = content_box();
        const auto cb_size = cb.size();

        // Box
        const auto x = std::floor(cb.min.x);
        const auto y = std::floor(cb.min.y + (cb_size.y - m_box_size) * 0.5f);
        const auto box = geometry::aabb2(x, y, x + m_box_size, y + m_box_size);

        draw_box(r, box, s.border_width, s.radius_small, m_checked ? m_box_checked : m_box_unchecked, st);

        // Check mark
        if (m_checked) {
            const auto point = [&](float u, float v) {
                return math::vec2(x + m_box_size * u, y + m_box_size * v);
            };
            const auto thickness = std::max(m_box_size * 0.13f, 1.5f);
            const auto color = s.primary.text.get(st);

            r.line(point(0.22f, 0.52f), point(0.42f, 0.72f), thickness)
                .fill_color(color)
                .draw();

            r.line(point(0.42f, 0.72f), point(0.78f, 0.30f), thickness)
                .fill_color(color)
                .draw();
        }

        // Label
        const auto text_size = m_text_layout.size();
        const auto origin = math::vec2(
            std::floor(box.max.x + m_spacing - m_text_layout.min.x),
            std::floor(cb.min.y + (cb_size.y - text_size.y) * 0.5f - m_text_layout.min.y)
        );

        r.push_scissor_rect(padding_box());
        draw_text(ctx, m_text, origin, s.secondary.text.get(st));
        r.pop_scissor_rect();
    }

    void checkbox_view::on_mouse_down(const mouse_button_event_args& e)
    {
        if (is_enabled() && is_primary_button(e)) {
            m_is_clicked = true;
        }
    }

    void checkbox_view::on_mouse_up(const mouse_button_event_args& e)
    {
        if (!is_primary_button(e) || !m_is_clicked) {
            return;
        }

        m_is_clicked = false;

        // m_is_entered is false if the pointer was dragged away: click is cancelled
        if (is_enabled() && m_is_entered && m_is_clickable) {
            toggle(); // must be last: the handler may destroy this view
        }
    }

    void checkbox_view::on_key_down(const keyboard_key_event_args& e)
    {
        if (is_enabled() && is_activation_key(e)) {
            m_key_pressed = true;
        }
    }

    void checkbox_view::on_key_up(const keyboard_key_event_args& e)
    {
        if (!is_activation_key(e) || !m_key_pressed) {
            return;
        }

        m_key_pressed = false;

        if (is_enabled() && m_is_clickable) {
            toggle(); // must be last: the handler may destroy this view
        }
    }

    void checkbox_view::on_focus_lost()
    {
        view::on_focus_lost();
        m_key_pressed = false;
    }

    void checkbox_view::toggle()
    {
        m_checked = !m_checked;

        // Copy: the handler may replace itself or destroy the checkbox
        if (auto handler = m_on_change) {
            handler(this, m_checked);
        }
    }

} // namespace tavros::ui
