#include <tavros/ui/button/radio_button.hpp>

#include <tavros/ui/layout/linear_layouter.hpp>

namespace tavros::ui
{

    namespace
    {
        /// The only place that recognizes a radio button among the siblings
        // TODO: remove RTTI
        radio_button* as_radio_button(widget* w) noexcept
        {
            return dynamic_cast<radio_button*>(w);
        }

    } // namespace

    radio_button::radio_button()
    {
        m_indicator.set_vertical_alignment(alignment::center);
        m_indicator.set_round(true);
        m_indicator.set_margin(thickness4(0.0f, 0.0f, k_radio_button_default_mark_gap, 0.0f));

        m_label.set_font_size(k_default_font_size);
        m_label.set_vertical_alignment(alignment::center);
        m_label.set_margin(thickness4(0.0f, 0.0f, k_radio_button_default_mark_gap, 0.0f));

        set_layouter(core::make_unique<linear_layouter>(orientation_axis::horizontal));
        set_padding(k_radio_button_default_padding);
        add_child(&m_indicator);
        add_child(&m_label);
        set_surface_role(surface_role::item);
    }

    void radio_button::set_text(core::string_view text)
    {
        m_label.set_text(text);
    }

    core::string_view radio_button::text() const noexcept
    {
        return label().text();
    }

    ui::label& radio_button::label() noexcept
    {
        return m_label;
    }

    const ui::label& radio_button::label() const noexcept
    {
        return m_label;
    }

    ui::mark_indicator& radio_button::indicator() noexcept
    {
        return m_indicator;
    }

    const ui::mark_indicator& radio_button::indicator() const noexcept
    {
        return m_indicator;
    }

    void radio_button::set_checked(bool checked)
    {
        if (is_checked() == checked) {
            return;
        }

        if (!checked) {
            m_indicator.set_mark(mark_kind::none);
            return;
        }

        uncheck_siblings();
        m_indicator.set_mark(mark_kind::dot);
        if (m_on_checked) {
            m_on_checked(*this);
        }
    }

    bool radio_button::is_checked() const noexcept
    {
        return m_indicator.mark() == mark_kind::dot;
    }

    radio_button* radio_button::checked_in_group() noexcept
    {
        if (is_checked()) {
            return this;
        }

        for (auto* w = prev(); w != nullptr; w = w->prev()) {
            if (auto* rb = as_radio_button(w); rb && rb->is_checked()) {
                return rb;
            }
        }

        for (auto* w = next(); w != nullptr; w = w->next()) {
            if (auto* rb = as_radio_button(w); rb && rb->is_checked()) {
                return rb;
            }
        }

        return nullptr;
    }

    void radio_button::set_on_checked(checked_handler handler)
    {
        m_on_checked = std::move(handler);
    }

    void radio_button::draw(ui_context& ctx, visual_state state)
    {
        panel::draw(ctx, state);
    }

    bool radio_button::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer;
    }

    bool radio_button::on_mouse_down(const mouse_down_event_args& e)
    {
        return e.button == mouse_button::primary;
    }

    bool radio_button::on_mouse_click(const mouse_click_event_args&)
    {
        set_checked(true);
        return true;
    }

    void radio_button::uncheck_siblings() noexcept
    {
        for (auto* w = prev(); w != nullptr; w = w->prev()) {
            if (auto* rb = as_radio_button(w)) {
                rb->m_indicator.set_mark(mark_kind::none);
            }
        }

        for (auto* w = next(); w != nullptr; w = w->next()) {
            if (auto* rb = as_radio_button(w)) {
                rb->m_indicator.set_mark(mark_kind::none);
            }
        }
    }

} // namespace tavros::ui
