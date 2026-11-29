#include <tavros/ui/button/button.hpp>
#include <tavros/ui/visual/text_draw.hpp>

namespace tavros::ui
{

    namespace
    {
        // Adapt these two to your event args
        bool is_primary_button(const mouse_button_event_args& e) noexcept
        {
            return e.button == mouse_button::left;
        }

        bool is_activation_key(const keyboard_key_event_args& e) noexcept
        {
            return e.key == keyboard_key::k_enter || e.key == keyboard_key::k_space;
        }
    } // namespace

    button_view::button_view(core::string_view name)
        : view(name)
    {
        set_focusable(true);
        set_text(name);
        set_clickable(true);
    }

    void button_view::set_text(std::string_view str)
    {
        m_str = str;
        m_dirty_text = true;
    }

    core::string_view button_view::text() const noexcept
    {
        return m_str;
    }

    void button_view::set_kind(button_kind kind) noexcept
    {
        m_kind = kind;
    }

    void button_view::set_font_size(float size) noexcept
    {
        m_font_size = size;
        m_dirty_text = true;
    }

    void button_view::set_on_click(click_handler handler)
    {
        m_on_click = std::move(handler);
    }

    void button_view::set_style_metrics_enabled(bool enabled) noexcept
    {
        m_use_style_metrics = enabled;
        m_style_revision = 0;
    }

    void button_view::resolve(ui_context& ctx)
    {
        if (m_style_revision != ctx.style_revision()) {
            const auto& s = ctx.style();

            if (m_use_style_metrics) {
                set_padding(thickness4(s.padding_x, s.padding_y, s.padding_x, s.padding_y));
                set_border(thickness4(s.border_width, s.border_width, s.border_width, s.border_width));
                set_border_radius(radius4(s.radius));
                set_min_size(math::vec2(0.0f, s.control_height));
            }

            auto* rm = &*ctx.render_system().resource_manager();
            auto  fnt = s.font_family.empty() ? rm->default_font() : rm->load_font(s.font_family);
            if (fnt.is_failed()) {
                rm->release_font(fnt);
                fnt = rm->default_font();
            }
            m_text.set_font(fnt);
            m_text.set_font_size(ctx.pt_to_px(m_font_size));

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

    math::vec2 button_view::measure(math::vec2 available_border_box_size) noexcept
    {
        TAV_UNUSED(available_border_box_size);

        m_text.set_line_wrap_width(-1.0f);
        m_text_layout = m_text.layout();

        return resolve_desired_size(m_text_layout.size());
    }

    void button_view::draw(ui_context& ctx)
    {
        view::draw(ctx);

        if (!is_visible()) {
            return;
        }

        const auto& s = ctx.style();
        const auto& colors = m_kind == button_kind::primary ? s.primary : s.secondary;
        const auto  st = make_widget_state(is_enabled(), is_clicked(), m_is_entered);
        auto&       r = ctx.ui_renderer();

        // Center the text; if it doesn't fit, keep its beginning visible
        const auto cb = content_box();
        const auto cb_size = cb.size();
        const auto text_size = m_text_layout.size();
        const auto origin = math::vec2(
            std::floor(cb.min.x + std::max((cb_size.x - text_size.x) * 0.5f, 0.0f) - m_text_layout.min.x),
            std::floor(cb.min.y + (cb_size.y - text_size.y) * 0.5f - m_text_layout.min.y)
        );

        r.push_scissor_rect(padding_box());
        draw_text(ctx, m_text, origin, colors.text.get(st));
        r.pop_scissor_rect();
    }

    void button_view::on_mouse_down(const mouse_button_event_args& e)
    {
        if (is_enabled() && is_primary_button(e)) {
            m_is_clicked = true;
        }
    }

    void button_view::on_mouse_up(const mouse_button_event_args& e)
    {
        if (!is_primary_button(e) || !m_is_clicked) {
            return;
        }

        m_is_clicked = false;

        // m_is_entered is false if the pointer was dragged away: click is cancelled
        if (is_enabled() && m_is_entered) {
            if (m_is_clickable) {
                click(); // must be last: the handler may destroy this view
            }
        }
    }

    void button_view::on_key_down(const keyboard_key_event_args& e)
    {
        if (is_enabled() && is_activation_key(e)) {
            m_key_pressed = true;
        }
    }

    void button_view::on_key_up(const keyboard_key_event_args& e)
    {
        if (!is_activation_key(e) || !m_key_pressed) {
            return;
        }

        m_key_pressed = false;

        if (is_enabled()) {
            click(); // must be last: the handler may destroy this view
        }
    }

    void button_view::on_focus_gained()
    {
        view::on_focus_gained();
    }

    void button_view::on_focus_lost()
    {
        view::on_focus_lost();
        m_key_pressed = false;
    }

    button_view* button_view::as_button() noexcept
    {
        return this;
    }

    void button_view::click()
    {
        // Copy: the handler may replace itself or destroy the button
        if (auto handler = m_on_click) {
            handler(this);
        }
    }

} // namespace tavros::ui
