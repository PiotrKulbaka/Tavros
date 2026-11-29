#include <tavros/ui/interactive/text_input.hpp>

#include <tavros/ui/visual/text_draw.hpp>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_blink_half_period = 0.53f; // s
        constexpr float k_multi_click_time = 0.4f;   // s

        system::text_clipboard& clipboard() noexcept
        {
            static system::text_clipboard instance;
            return instance;
        }

        // Adapt these three to your event args
        bool is_primary_button(const mouse_down_event_args& e) noexcept
        {
            return e.button == mouse_button::left;
        }

        math::vec2 event_pos(const mouse_down_event_args& e) noexcept
        {
            return e.pos;
        }

        char32_t event_char(const key_press_event_args& e) noexcept
        {
            return static_cast<char32_t>(e.key_char);
        }

        base_style input_box_style() noexcept
        {
            return {
                .background = {.normal = 0xFF1D1B1A, .hovered = 0xFF211F1E, .pressed = 0xFF1D1B1A, .disabled = 0xFF2A2726},
                .border = {.normal = 0xFF625752, .hovered = 0xFF796C66, .pressed = 0xFF625752, .disabled = 0xFF443E3B},
                .outer_shadow = {.normal = 0x00000000, .hovered = 0x00000000, .pressed = 0x00000000, .disabled = 0x00000000},
                .inner_shadow = {.normal = 0x40000000, .hovered = 0x40000000, .pressed = 0x40000000, .disabled = 0x00000000},
                .inner_shadow_radius = 2.0f,
                .inner_shadow_bias = 1.0f,
                .outer_shadow_radius = 0.0f,
                .outer_shadow_bias = 0.0f
            };
        }

        void draw_box(renderer::ui_renderer& r, geometry::aabb2 box, float border, float radius, const base_style& s, widget_state st, math::color32 border_color)
        {
            const auto inner = geometry::aabb2(box.min.x + border, box.min.y + border, box.max.x - border, box.max.y - border);
            const auto outer_radius = radius4(radius);
            const auto inner_radius = radius4(std::max(radius - border, 0.0f));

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
                .fill_color(border_color)
                .draw();
        }
    } // namespace

    text_input_view::text_input_view(core::string_view name)
        : view(name)
        , m_box_style(input_box_style())
    {
        set_focusable(true);
        set_clickable(true);
        set_padding(thickness4(8.0f, 4.0f, 8.0f, 4.0f));
    }

    void text_input_view::set_clipboard(system::text_clipboard value)
    {
        clipboard() = std::move(value);
    }

    void text_input_view::set_text(std::string_view str)
    {
        m_edit.set_text(str);
        sync_text();
    }

    core::string_view text_input_view::text() const noexcept
    {
        return m_utf8;
    }

    void text_input_view::set_placeholder(std::string_view str)
    {
        m_placeholder = str;
        m_dirty_text = true;
    }

    void text_input_view::set_max_length(size_t length) noexcept
    {
        m_edit.set_max_length(length);
    }

    void text_input_view::set_font_size(float size) noexcept
    {
        m_font_size = size;
        m_style_revision = 0;
    }

    void text_input_view::set_colors(const text_input_colors& colors) noexcept
    {
        m_colors = colors;
    }

    void text_input_view::set_box_style(const base_style& style) noexcept
    {
        m_box_style = style;
    }

    void text_input_view::set_on_change(text_handler handler)
    {
        m_on_change = std::move(handler);
    }

    void text_input_view::set_on_submit(text_handler handler)
    {
        m_on_submit = std::move(handler);
    }

    void text_input_view::resolve(ui_context& ctx)
    {
        if (m_style_revision != ctx.style_revision()) {
            const auto& s = ctx.style();

            auto* rm = &*ctx.render_system().resource_manager();
            auto  fnt = s.font_family.empty() ? rm->default_font() : rm->load_font(s.font_family);
            if (fnt.is_failed()) {
                rm->release_font(fnt);
                fnt = rm->default_font();
            }

            const float font_px = ctx.pt_to_px(m_font_size);
            for (auto* t : {&m_text, &m_probe, &m_hint}) {
                t->set_font(fnt);
                t->set_font_size(font_px);
                t->set_line_wrap_width(-1.0f);
            }

            m_line_height = std::ceil(font_px * 1.25f);
            m_default_width = ctx.pt_to_px(150.0f);
            m_caret_width = std::max(1.0f, std::floor(ctx.pt_to_px(0.75f)));
            m_click_distance = ctx.pt_to_px(3.0f);

            m_style_revision = ctx.style_revision();
            m_dirty_text = true;
        }

        update_layout();

        view::resolve(ctx);
    }

    math::vec2 text_input_view::measure(math::vec2 available_border_box_size) noexcept
    {
        TAV_UNUSED(available_border_box_size);

        return resolve_desired_size(math::vec2(m_default_width, m_line_height));
    }

    void text_input_view::update(float dt)
    {
        view::update(dt);

        m_blink_time += dt;
        m_since_click += dt;
    }

    void text_input_view::draw(ui_context& ctx)
    {
        if (!is_visible()) {
            return;
        }

        view::draw(ctx);

        update_layout(); // the text could change after resolve
        update_scroll();

        const auto& s = ctx.style();
        const bool  focused = has_focus() && is_enabled();
        const auto  st = make_widget_state(is_enabled(), false, m_is_entered);
        auto&       r = ctx.ui_renderer();

        draw_box(r, border_box(), s.border_width, s.radius, m_box_style, st, focused ? m_colors.focus_border : m_box_style.border.get(st));

        const auto cb = content_box();
        const auto cb_size = cb.size();
        const auto line_size = m_line_layout.size();
        const auto origin = math::vec2(
            std::floor(cb.min.x - m_scroll),
            std::floor(cb.min.y + (cb_size.y - line_size.y) * 0.5f - m_line_layout.min.y)
        );
        const float top = std::floor(cb.min.y + (cb_size.y - m_line_height) * 0.5f);
        const float bottom = top + m_line_height;

        r.push_scissor_rect(cb);

        // Selection goes under the text
        if (m_edit.has_selection()) {
            const auto selection = geometry::aabb2(
                origin.x + caret_x(m_edit.selection_begin()), top,
                origin.x + caret_x(m_edit.selection_end()), bottom
            );

            r.rect(selection)
                .fill_color(focused ? m_colors.selection : m_colors.selection_inactive)
                .draw();
        }

        if (m_utf8.empty()) {
            draw_text(ctx, m_hint, origin, m_colors.placeholder);
        } else {
            draw_text(ctx, m_text, origin, is_enabled() ? m_colors.text : m_colors.text_disabled);
        }

        if (focused && std::fmod(m_blink_time, k_blink_half_period * 2.0f) < k_blink_half_period) {
            const float x = std::floor(origin.x + caret_x(m_edit.caret()));

            r.rect(geometry::aabb2(x, top, x + m_caret_width, bottom))
                .fill_color(m_colors.caret)
                .draw();
        }

        r.pop_scissor_rect();
    }

    void text_input_view::on_mouse_down(const mouse_down_event_args& e)
    {
        if (!is_enabled() || !is_primary_button(e)) {
            return;
        }

        const auto pos = event_pos(e);
        const bool repeated = m_since_click < k_multi_click_time
                           && math::squared_length(pos - m_click_pos) <= m_click_distance * m_click_distance;

        m_click_count = repeated ? m_click_count % 3 + 1 : 1;
        m_click_pos = pos;
        m_since_click = 0.0f;
        m_blink_time = 0.0f;
        m_is_clicked = true;

        update_layout();
        const float x = to_text_x(pos.x);

        if (m_click_count == 1) {
            m_edit.set_caret(nearest_caret(x), m_shift[0] || m_shift[1]);
        } else if (m_click_count == 2) {
            m_edit.select_word_at(char_at(x));
        } else {
            m_edit.select_all();
        }
    }

    void text_input_view::on_mouse_move(const mouse_move_event_args& e)
    {
        // Drag selection. Adapt the position field if needed
        if (m_is_clicked && m_click_count == 1 && is_enabled()) {
            update_layout();
            m_edit.set_caret(nearest_caret(to_text_x(e.pos.x)), true);
            m_blink_time = 0.0f;
        }
    }

    void text_input_view::on_mouse_up(const mouse_up_event_args& e)
    {
        if (is_primary_button(e)) {
            m_is_clicked = false;
        }
    }

    void text_input_view::on_key_down(const keyboard_key_down_event_args& e)
    {
        if (e.key == keyboard_key::k_lshift) {
            m_shift[0] = true;
        } else if (e.key == keyboard_key::k_rshift) {
            m_shift[1] = true;
        } else if (e.key == keyboard_key::k_lcontrol) {
            m_ctrl[0] = true;
        } else if (e.key == keyboard_key::k_rcontrol) {
            m_ctrl[1] = true;
        }

        if (!is_enabled()) {
            return;
        }

        const bool shift = m_shift[0] || m_shift[1];
        const bool ctrl = m_ctrl[0] || m_ctrl[1];
        bool       changed = false;

        switch (e.key) {
        case keyboard_key::k_left:
            m_edit.move_left(shift, ctrl);
            break;
        case keyboard_key::k_right:
            m_edit.move_right(shift, ctrl);
            break;
        case keyboard_key::k_home:
            m_edit.move_home(shift);
            break;
        case keyboard_key::k_end:
            m_edit.move_end(shift);
            break;
        case keyboard_key::k_backspace:
            changed = m_edit.erase_backward(ctrl);
            break;
        case keyboard_key::k_delete:
            changed = m_edit.erase_forward(ctrl);
            break;
        case keyboard_key::k_A:
            if (ctrl) {
                m_edit.select_all();
            }
            break;
        case keyboard_key::k_C:
            if (ctrl) {
                copy_selection();
            }
            break;
        case keyboard_key::k_X:
            if (ctrl && m_edit.has_selection() && clipboard().write) {
                copy_selection();
                changed = m_edit.erase_backward(false);
            }
            break;
        case keyboard_key::k_V:
            if (ctrl && clipboard().read) {
                changed = m_edit.insert(clipboard().read());
            }
            break;
        case keyboard_key::k_enter:
            notify(m_on_submit); // must be last
            return;
        default:
            return;
        }

        m_blink_time = 0.0f;

        if (changed) {
            sync_text();
            notify(m_on_change); // must be last
        }
    }

    void text_input_view::on_key_up(const keyboard_key_up_event_args& e)
    {
        if (e.key == keyboard_key::k_lshift) {
            m_shift[0] = false;
        } else if (e.key == keyboard_key::k_rshift) {
            m_shift[1] = false;
        } else if (e.key == keyboard_key::k_lcontrol) {
            m_ctrl[0] = false;
        } else if (e.key == keyboard_key::k_rcontrol) {
            m_ctrl[1] = false;
        }
    }

    void text_input_view::on_key_press(const key_press_event_args& e)
    {
        if (is_enabled() && m_edit.insert_char(event_char(e))) {
            m_blink_time = 0.0f;
            sync_text();
            notify(m_on_change); // must be last
        }
    }

    void text_input_view::on_focus_gained()
    {
        view::on_focus_gained();
        m_blink_time = 0.0f;
    }

    void text_input_view::on_focus_lost()
    {
        view::on_focus_lost();

        // Key up events will go to another view
        m_shift[0] = m_shift[1] = false;
        m_ctrl[0] = m_ctrl[1] = false;
        m_is_clicked = false;
    }

    void text_input_view::sync_text()
    {
        m_utf8 = m_edit.text();
        m_dirty_text = true;
    }

    void text_input_view::update_layout()
    {
        if (!m_dirty_text || m_style_revision == 0) {
            return; // nothing to do, or the font is not set yet
        }

        m_text.clear();
        m_text.append_text(m_utf8);
        m_text.layout();

        m_hint.clear();
        m_hint.append_text(m_placeholder);
        m_hint.layout();

        // The pen position of every glyph is a caret position, the sentinel gives the last one.
        // It also keeps the line height independent of the content.
        m_probe.clear();
        m_probe.append_text(m_utf8);
        m_probe.append_text("|");
        m_line_layout = m_probe.layout();

        m_caret_x.clear();
        m_probe.text().view<const renderer::position2d_c>().each([&](const auto& p) {
            m_caret_x.push_back(p.value.x);
        });
        std::sort(m_caret_x.begin(), m_caret_x.end());

        m_dirty_text = false;
    }

    void text_input_view::update_scroll() noexcept
    {
        const float width = std::max(content_box().size().x - m_caret_width, 0.0f);
        const float x = caret_x(m_edit.caret());
        const float max_scroll = std::max(caret_x(m_edit.size()) - width, 0.0f);

        // Keep the caret visible
        if (x - m_scroll > width) {
            m_scroll = x - width;
        } else if (x < m_scroll) {
            m_scroll = x;
        }

        m_scroll = std::clamp(m_scroll, 0.0f, max_scroll);
    }

    void text_input_view::copy_selection() const
    {
        if (m_edit.has_selection() && clipboard().write) {
            clipboard().write(m_edit.selected_text());
        }
    }

    void text_input_view::notify(const text_handler& handler)
    {
        // Copies: the handler may replace itself, change the text or destroy the view
        if (auto copy = handler) {
            const auto value = m_utf8;
            copy(this, value);
        }
    }

    float text_input_view::caret_x(size_t index) const noexcept
    {
        return m_caret_x.empty() ? 0.0f : m_caret_x[std::min(index, m_caret_x.size() - 1)];
    }

    float text_input_view::to_text_x(float screen_x) const noexcept
    {
        return screen_x - content_box().min.x + m_scroll;
    }

    size_t text_input_view::nearest_caret(float text_x) const noexcept
    {
        size_t best = 0;
        for (size_t i = 1; i <= m_edit.size(); ++i) {
            if (std::abs(caret_x(i) - text_x) < std::abs(caret_x(best) - text_x)) {
                best = i;
            }
        }
        return best;
    }

    size_t text_input_view::char_at(float text_x) const noexcept
    {
        size_t index = 0;
        while (index + 1 < m_edit.size() && caret_x(index + 1) <= text_x) {
            ++index;
        }
        return index;
    }

} // namespace tavros::ui
