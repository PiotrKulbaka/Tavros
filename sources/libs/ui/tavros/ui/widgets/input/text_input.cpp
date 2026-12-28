#include <tavros/ui/widgets/input/text_input.hpp>

#include <tavros/core/utf.hpp>
#include <tavros/system/application.hpp>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_blink_period = 1.0f; // seconds, the caret is visible during the first half
    } // namespace

    text_input::text_input()
    {
        m_line.set_horizontal_alignment(alignment::start);
        m_line.set_vertical_alignment(alignment::start);
        m_placeholder.set_font_color(math::color32(0x8a, 0x8a, 0x93));
        m_placeholder.set_text("Placeholder");

        add_child(&m_line);
        add_child(&m_placeholder);

        set_surface_role(surface_role::field);
    }

    bool text_input::is_char_allowed(char32) const noexcept
    {
        return true;
    }

    core::string text_input::filtered(core::string_view utf8) const
    {
        core::string out;
        const char*  it = utf8.data();
        const char*  end = it + utf8.size();

        while (it < end) {
            char32 cp = core::extract_utf8_codepoint(it, end, &it);

            if (cp == U'\r') {
                if (it < end && *it == '\n') {
                    continue; // CRLF: the LF comes next
                }
                cp = U'\n';
            }
            if (!core::is_unicode_valid(cp) || !is_char_allowed(cp)) {
                continue;
            }
            if (cp != U'\n' && cp != U'\t' && core::is_unicode_control(cp)) {
                continue;
            }

            char        buffer[4];
            const char* e = core::encode_utf8_codepoint(cp, buffer);
            out.append(buffer, static_cast<size_t>(e - buffer));
        }
        return out;
    }

    void text_input::set_text(core::string_view utf8)
    {
        const auto f = filtered(utf8);
        if (f == m_line.text()) {
            return;
        }
        m_line.set_text(f);
        commit(true);
        m_line.scroll_to_pos(0);
    }

    core::string_view text_input::text() const noexcept
    {
        return m_line.text();
    }

    void text_input::set_text_alignment(text_align align) noexcept
    {
        m_line.set_text_alignment(align);
    }

    text_align text_input::text_alignment() const noexcept
    {
        return m_line.text_alignment();
    }

    void text_input::set_font_family(core::string_view family)
    {
        m_line.set_font_family(family);
    }

    core::string_view text_input::font_family() const noexcept
    {
        return m_line.font_family();
    }

    void text_input::set_font_size(float size) noexcept
    {
        m_line.set_font_size(size);
    }

    float text_input::font_size() const noexcept
    {
        return m_line.font_size();
    }

    float text_input::line_height() const noexcept
    {
        return m_line.line_height();
    }

    float text_input::cell_width() const noexcept
    {
        return m_line.cell_width();
    }

    void text_input::set_font_color(math::color32 color) noexcept
    {
        m_line.set_font_color(color);
    }

    math::color32 text_input::font_color() const noexcept
    {
        return m_line.font_color();
    }

    void text_input::set_word_wrap(bool enabled) noexcept
    {
        m_line.set_word_wrap(enabled);
    }

    bool text_input::word_wrap() const noexcept
    {
        return m_line.word_wrap();
    }

    void text_input::set_placeholder(core::string_view utf8)
    {
        m_placeholder.set_text(utf8);
    }

    core::string_view text_input::placeholder() const noexcept
    {
        return m_placeholder.text();
    }

    ui::label& text_input::placeholder_label() noexcept
    {
        return m_placeholder;
    }

    const ui::label& text_input::placeholder_label() const noexcept
    {
        return m_placeholder;
    }

    void text_input::set_max_length(size_t length)
    {
        m_line.set_max_length(length);
    }

    size_t text_input::length() const noexcept
    {
        return m_line.length();
    }

    void text_input::set_rows(int32 rows)
    {
        m_line.set_rows(rows);
    }

    void text_input::set_columns(int32 columns)
    {
        m_line.set_columns(columns);
    }

    void text_input::set_on_changed(text_handler handler)
    {
        m_on_changed = std::move(handler);
    }

    void text_input::set_on_submit(text_handler handler)
    {
        m_on_submit = std::move(handler);
    }

    void text_input::commit(bool changed)
    {
        m_blink = 0.0f;
        if (changed && m_on_changed) {
            m_on_changed(*this);
        }
    }

    void text_input::select_words_to_mouse()
    {
        const ssize_t glyph = m_line.glyph_index_at(m_mouse);
        if (glyph < 0) {
            return;
        }

        // The word under the mouse, united with the initial one
        m_line.select_word_at_pos(static_cast<size_t>(glyph));
        const size_t begin = m_line.selection_begin_pos();
        const size_t end = m_line.selection_end_pos();

        const bool backward = begin < m_word_begin;
        m_line.set_caret_pos(backward ? m_word_end : m_word_begin);
        m_line.set_caret_pos(backward ? begin : end, true);
    }

    void text_input::on_update(update_context& ctx)
    {
        m_placeholder.set_visible(m_line.length() == 0);

        if (m_is_selecting) {
            if (m_by_word) {
                select_words_to_mouse();
            } else {
                m_line.set_caret_pos(m_line.caret_pos_at(m_mouse), true);
            }
            m_line.scroll_to_pos(m_line.caret_pos());
        }

        m_blink = std::fmod(m_blink + ctx.delta_time(), k_blink_period);
    }

    void text_input::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);

        if (!(m_has_focus && !state.has_flag(visual_state_flags::disabled))) {
            return;
        }

        if (m_blink >= k_blink_period * 0.6f) {
            return;
        }

        // One pixel wide, snapped to the pixel grid to stay sharp
        const auto  box = m_line.caret_box();
        const aabb2 caret({std::round(box.min.x - 0.5f), std::round(box.min.y)}, {std::round(box.max.x + 0.5f), std::round(box.max.y)});

        ctx.painter().draw_caret(ctx, caret, bounds(), state);
    }

    bool text_input::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer || capability == widget_capability::focus || capability == widget_capability::command;
    }

    void text_input::on_focus_gained()
    {
        m_has_focus = true;
        m_blink = 0.0f;
    }

    void text_input::on_focus_lost()
    {
        m_has_focus = false;
        m_is_selecting = false;
    }

    bool text_input::on_mouse_down(const mouse_down_event_args& e)
    {
        if (e.button != mouse_button::primary) {
            return false;
        }

        m_mouse = e.pos;
        m_blink = 0.0f;

        if (e.click_count == 2) {
            if (const ssize_t glyph = m_line.glyph_index_at(m_mouse); glyph >= 0) {
                m_line.select_word_at_pos(static_cast<size_t>(glyph));
                m_word_begin = m_line.selection_begin_pos();
                m_word_end = m_line.selection_end_pos();
            }
        } else if (e.click_count > 2) {
            m_line.select_all();
        } else {
            m_line.set_caret_pos(m_line.caret_pos_at(m_mouse), e.modifiers.shift);
        }

        m_by_word = e.click_count == 2;
        m_is_selecting = e.click_count < 3; // a triple click selects everything, no drag
        return true;
    }

    bool text_input::on_mouse_move(const mouse_move_event_args& e)
    {
        m_mouse = e.pos;
        return m_is_selecting;
    }

    bool text_input::on_mouse_up(const mouse_up_event_args& e)
    {
        if (e.button != mouse_button::primary) {
            return false;
        }
        m_is_selecting = false;
        return true;
    }

    void text_input::on_mouse_capture_lost(const mouse_capture_lost_event_args&)
    {
        m_is_selecting = false;
    }

    bool text_input::on_key_down(const keyboard_key_down_event_args& e)
    {
        m_blink = 0.0f;

        if (e.key != keyboard_key::k_enter) {
            return false;
        }

        if (is_char_allowed(U'\n')) {
            commit(m_line.insert_char(U'\n'));
            m_line.scroll_to_caret();
        } else if (m_on_submit) {
            m_on_submit(*this);
        }
        return true;
    }

    bool text_input::on_key_press(const key_press_event_args& e)
    {
        // Enter, Backspace, Tab and Ctrl+letter come as control characters, they are handled in on_key_down
        if (e.key_char < 0x20 || e.key_char == 0x7f) {
            return false;
        }

        const auto c = e.key_char;
        if (!core::is_unicode_valid(c) || !is_char_allowed(c)) {
            return false;
        }

        commit(m_line.insert_char(c));
        m_line.scroll_to_caret();
        return true;
    }

    bool text_input::on_command(const command_event_args& e)
    {
        m_blink = 0.0f;

        const bool extend = e.modifiers.shift;
        const bool by_word = e.modifiers.ctrl; // by word, or to the edge of the text for start/end

        switch (e.cmd) {
        case command_type::copy:
            [[fallthrough]];
        case command_type::cut:
            if (m_line.has_selection()) {
                auto& cb = system::application::instance().get_clipboard();
                cb.set_text(m_line.selected_text());
                if (e.cmd == command_type::cut) {
                    commit(m_line.erase_selection());
                    m_line.scroll_to_caret();
                }
            }
            return true;

        case command_type::paste: {
            auto&        cb = system::application::instance().get_clipboard();
            core::string text;
            cb.get_text(text);
            if (const core::string clip = filtered(text); !clip.empty()) {
                commit(m_line.insert_text(clip));
                m_line.scroll_to_caret();
            }
            return true;
        }

        case command_type::select_all:
            m_line.select_all();
            m_line.scroll_to_caret();
            return true;

        case command_type::move_left:
            m_line.move_caret_left(extend, by_word);
            m_line.scroll_to_caret();
            return true;
        case command_type::move_right:
            m_line.move_caret_right(extend, by_word);
            m_line.scroll_to_caret();
            return true;
        case command_type::move_up:
            m_line.move_caret_up(extend);
            m_line.scroll_to_caret();
            return true;
        case command_type::move_down:
            m_line.move_caret_down(extend);
            m_line.scroll_to_caret();
            return true;
        case command_type::move_start:
            m_line.move_caret_home(extend, by_word);
            m_line.scroll_to_caret();
            return true;
        case command_type::move_end:
            m_line.move_caret_end(extend, by_word);
            m_line.scroll_to_caret();
            return true;

        case command_type::delete_backward:
            commit(m_line.erase_backward(by_word));
            m_line.scroll_to_caret();
            return true;
        case command_type::delete_forward:
            commit(m_line.erase_forward(by_word));
            m_line.scroll_to_caret();
            return true;

        default:
            return false; // undo/redo are not supported yet
        }
    }

} // namespace tavros::ui
