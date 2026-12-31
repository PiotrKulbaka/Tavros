#include <tavros/ui/widgets/input/dropdown.hpp>

#include <tavros/ui/layout/linear_layouter.hpp>

namespace tavros::ui
{

    namespace
    {
        constexpr float  k_dropdown_min_width = 160.0f;
        constexpr float  k_list_max_height = 200.0f;
        constexpr float  k_dropdown_padding = 4.0f;
        constexpr uint32 k_popup_layer = 1; // Above the windows of the layer 0
    } // namespace

    dropdown::dropdown()
    {
        set_content_flow(content_flow::right_to_left);

        set_surface_role(surface_role::field);
        icon().show_background(false);
        icon().show_border(false);
        icon().set_icon(icon_kind::arrow_down);

        m_list.set_axes(false, true);
        // The top left corner of the list is at the bottom left corner of the dropdown
        m_list.set_overlay({.anchor = {0.0f, 1.0f}, .layer = k_popup_layer});
        m_list.set_visible(false);
        m_list.content().set_layouter(core::make_unique<linear_layouter>(content_flow::top_to_bottom, 2.0f));
        m_list.set_padding(2.0f);
        set_max_list_height(k_list_max_height);

        set_min_size(math::vec2(k_dropdown_min_width, 0.0f));
        add_child(&m_list);
    }

    int32 dropdown::add_item(core::string_view text)
    {
        const auto index = m_count++;

        if (index < static_cast<int32>(m_items.size())) {
            m_items[index]->set_text(text);
            m_items[index]->set_visible(true);
            return index;
        }

        auto item = core::make_unique<dropdown_item>(text);
        item->set_on_clicked([this, index] {
            set_selected_index(index);
            set_open(false);
        });

        m_list.content().add_child(item.get());
        m_items.push_back(std::move(item));
        return index;
    }

    void dropdown::add_items(core::buffer_view<const core::string_view> texts)
    {
        for (const auto text : texts) {
            add_item(text);
        }
    }

    int32 dropdown::item_count() const noexcept
    {
        return m_count;
    }

    void dropdown::clear_items()
    {
        for (int32 i = 0; i < m_count; ++i) {
            m_items[i]->set_selected(false);
            m_items[i]->set_visible(false);
        }
        m_count = 0;
        m_selected = -1;
        update_header();
    }

    void dropdown::set_placeholder(core::string_view text)
    {
        m_placeholder = text;
        update_header();
    }

    void dropdown::set_selected_index(int32 index)
    {
        if (index < -1 || index >= item_count() || index == m_selected) {
            return;
        }

        if (m_selected >= 0) {
            m_items[m_selected]->set_selected(false);
        }
        m_selected = index;
        if (m_selected >= 0) {
            m_items[m_selected]->set_selected(true);
        }
        update_header();

        const auto item_bounds = m_items[m_selected]->bounds();
        m_list.scroll_to_view(item_bounds);

        if (m_on_selected) {
            m_on_selected(*this, m_selected);
        }
    }

    int32 dropdown::selected_index() const noexcept
    {
        return m_selected;
    }

    void dropdown::set_on_selected(select_handler handler)
    {
        m_on_selected = std::move(handler);
    }

    void dropdown::set_open(bool open) noexcept
    {
        if (m_open == open) {
            return;
        }
        m_open = open;
        m_list.set_visible(open);
        icon().set_icon(open ? icon_kind::arrow_up : icon_kind::arrow_down);
    }

    bool dropdown::is_open() const noexcept
    {
        return m_open;
    }

    void dropdown::set_max_list_height(float height) noexcept
    {
        m_list.set_max_size(math::vec2(k_max_ui_size, height));
    }

    bool dropdown::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer
            || capability == widget_capability::focus
            || capability == widget_capability::command
            || capability == widget_capability::wheel;
    }

    bool dropdown::on_mouse_down(const mouse_down_event_args& e)
    {
        // The events of the list bubble up to here too, only the header opens and closes it
        return e.button == mouse_button::primary && hit_test(e.pos);
    }

    bool dropdown::on_mouse_click(const mouse_click_event_args& e)
    {
        if (!hit_test(e.pos)) {
            return false;
        }
        set_open(!m_open);
        return true;
    }

    void dropdown::on_update(update_context& ctx)
    {
        labeled_icon::on_update(ctx);

        // An overlay is not stretched by the parent: the list is not narrower than the header
        if (m_open) {
            m_list.set_min_size(math::vec2(bounds().size().x, 0.0f));
        }
    }

    void dropdown::on_focus_lost()
    {
        set_open(false);
    }

    bool dropdown::on_key_down(const keyboard_key_down_event_args& e)
    {
        if (m_open && e.key == keyboard_key::k_escape) {
            set_open(false);
            return true;
        }
        return false;
    }

    bool dropdown::on_mouse_wheel(const mouse_wheel_event_args& e)
    {
        if (e.wheel_delta.y > 0.0f) {
            set_selected_index(math::clamp(selected_index() - 1, 0, item_count() - 1));
            return true;
        } else {
            set_selected_index(math::clamp(selected_index() + 1, 0, item_count() - 1));
            return true;
        }
        return false;
    }

    bool dropdown::on_command(const command_event_args& e)
    {
        if (m_count == 0) {
            return false;
        }

        switch (e.cmd) {
        case command_type::move_left:
            [[fallthrough]];
        case command_type::move_up:
            set_selected_index(math::clamp(selected_index() - 1, 0, item_count() - 1));
            break;
        case command_type::move_right:
            [[fallthrough]];
        case command_type::move_down:
            set_selected_index(math::clamp(selected_index() + 1, 0, item_count() - 1));
            break;
        default:
            return false;
        }
        return true;
    }

    void dropdown::update_header()
    {
        set_text(m_selected >= 0 ? m_items[m_selected]->text() : core::string_view(m_placeholder));
    }

} // namespace tavros::ui
