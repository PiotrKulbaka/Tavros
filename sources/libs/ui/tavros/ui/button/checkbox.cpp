#include <tavros/ui/button/checkbox.hpp>
#include <tavros/ui/layout/linear_layouter.hpp>

namespace tavros::ui
{

    checkbox::checkbox()
    {
        m_text_style = k_checkbox_default_text_colors;

        m_indicator.set_vertical_alignment(v_alignment::center);
        m_indicator.set_mark_square(true);
        m_indicator.set_margin(thickness4(0.0f, 0.0f, k_checkbox_default_mark_gap, 0.0f));

        m_label.set_font_size(k_checkbox_default_font_size);
        m_label.set_vertical_alignment(v_alignment::center);

        set_layouter(core::make_unique<linear_layouter>(content_orient::horizontal));
        set_padding(k_checkbox_default_padding);
        add_child(&m_indicator);
        add_child(&m_label);
    }

    void checkbox::set_text(core::string_view text)
    {
        m_label.set_text(text);
    }

    core::string_view checkbox::text() const noexcept
    {
        return label().text();
    }

    ui::label& checkbox::label() noexcept
    {
        return m_label;
    }

    const ui::label& checkbox::label() const noexcept
    {
        return m_label;
    }

    ui::mark_indicator& checkbox::indicator() noexcept
    {
        return m_indicator;
    }

    const ui::mark_indicator& checkbox::indicator() const noexcept
    {
        return m_indicator;
    }

    void checkbox::set_checked(bool checked)
    {
        if (is_checked() == checked) {
            return;
        }

        m_indicator.set_mark(checked ? mark_kind::check : mark_kind::none);
        if (m_on_toggled) {
            m_on_toggled(*this);
        }
    }

    bool checkbox::is_checked() const noexcept
    {
        return m_indicator.mark() == mark_kind::check;
    }

    void checkbox::set_on_toggled(toggle_handler handler)
    {
        m_on_toggled = std::move(handler);
    }

    void checkbox::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        m_label.set_font_color(m_text_style.get(state));
        panel::draw(ctx, state);
    }

    bool checkbox::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool checkbox::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool checkbox::on_mouse_click(const mouse_click_event_args&)
    {
        set_checked(!is_checked());
        return true;
    }

} // namespace tavros::ui
