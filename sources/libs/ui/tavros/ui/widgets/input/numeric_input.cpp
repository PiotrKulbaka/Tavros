#include <tavros/ui/widgets/input/numeric_input.hpp>

#include <tavros/system/application.hpp>

#include <cmath>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_blink_period = 1.0f; // seconds, the caret is visible during the first part

        bool is_number_char(char32 c) noexcept
        {
            return (c >= U'0' && c <= U'9') || c == U'-' || c == U'+' || c == U'.' || c == U','
                || c == U'e' || c == U'E';
        }
    } // namespace

    numeric_input::numeric_input()
    {
        m_line.set_horizontal_alignment(alignment::start);
        m_line.set_vertical_alignment(alignment::start);
        m_line.set_word_wrap(false);
        m_line.set_rows(1);
        m_line.set_max_length(k_max_length);

        add_child(&m_line);

        set_surface_role(surface_role::field);
        refresh();
    }

    void numeric_input::set_value(double val)
    {
        m_number.set_value(val);
        refresh();
    }

    double numeric_input::value() const noexcept
    {
        return m_number.value();
    }

    bool numeric_input::set_text(core::string_view utf8)
    {
        double val = 0.0;
        if (!m_number.parse(utf8, val)) {
            return false;
        }
        set_value(val);
        return true;
    }

    core::string_view numeric_input::text() const noexcept
    {
        return m_line.text();
    }

    void numeric_input::set_range(double min, double max)
    {
        m_number.set_range(min, max);
        refresh();
    }

    double numeric_input::min() const noexcept
    {
        return m_number.min();
    }

    double numeric_input::max() const noexcept
    {
        return m_number.max();
    }

    void numeric_input::set_step(double step) noexcept
    {
        m_number.set_step(step);
    }

    double numeric_input::step() const noexcept
    {
        return m_number.step();
    }

    void numeric_input::set_precision(int32 digits)
    {
        m_number.set_precision(digits);
        refresh();
    }

    int32 numeric_input::precision() const noexcept
    {
        return m_number.precision();
    }

    void numeric_input::set_text_alignment(text_align align) noexcept
    {
        m_line.set_text_alignment(align);
    }

    void numeric_input::set_font_family(core::string_view family)
    {
        m_line.set_font_family(family);
    }

    void numeric_input::set_font_size(float size) noexcept
    {
        m_line.set_font_size(size);
    }

    void numeric_input::set_font_color(math::color32 color) noexcept
    {
        m_line.set_font_color(color);
    }

    void numeric_input::set_columns(int32 columns)
    {
        m_line.set_columns(columns);
    }

    void numeric_input::set_on_changed(handler h)
    {
        m_on_changed = std::move(h);
    }

    void numeric_input::set_on_submit(handler h)
    {
        m_on_submit = std::move(h);
    }

    void numeric_input::apply()
    {
        // An untouched text is not parsed: it must not change the value
        if (!m_is_dirty) {
            return;
        }

        const double before = m_number.value();
        double       val = 0.0;
        if (m_number.parse(m_line.text(), val)) {
            m_number.set_value(val);
        }
        refresh();

        if (m_number.value() != before) {
            notify_changed();
        }
    }

    void numeric_input::step_by(int64 count)
    {
        apply();
        if (m_number.step_by(count)) {
            refresh();
            notify_changed();
        }
    }

    void numeric_input::refresh()
    {
        m_line.set_text(m_number.format());
        m_line.move_caret_end(false, false);
        m_line.scroll_to_pos(0);
        m_is_dirty = false;
        m_blink = 0.0f;
    }

    void numeric_input::edited(bool changed)
    {
        m_is_dirty = m_is_dirty || changed;
        m_blink = 0.0f;
        m_line.scroll_to_caret();
    }

    void numeric_input::notify_changed()
    {
        if (m_on_changed) {
            m_on_changed(*this);
        }
    }

    void numeric_input::on_update(update_context& ctx)
    {
        if (m_is_selecting) {
            m_line.set_caret_pos(m_line.caret_pos_at(m_mouse), true);
            m_line.scroll_to_pos(m_line.caret_pos());
        }

        // Highlight a text that is not a number
        double     val = 0.0;
        const bool wrong = m_is_dirty && !m_number.parse(m_line.text(), val);
        if (wrong != m_is_wrong) {
            m_is_wrong = wrong;
            set_semantic(wrong ? semantic_type::danger : semantic_type::inherit);
        }

        m_blink = std::fmod(m_blink + ctx.delta_time(), k_blink_period);
    }

    void numeric_input::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);

        if (!m_has_focus || state.has_flag(visual_state_flags::disabled) || m_blink >= k_blink_period * 0.6f) {
            return;
        }

        // One pixel wide, snapped to the pixel grid to stay sharp
        const auto  box = m_line.caret_box();
        const aabb2 caret({std::round(box.min.x - 0.5f), std::round(box.min.y)}, {std::round(box.max.x + 0.5f), std::round(box.max.y)});

        ctx.painter().draw_caret(ctx, caret, bounds(), state);
    }

    bool numeric_input::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::pointer || capability == widget_capability::focus
            || capability == widget_capability::command || capability == widget_capability::wheel;
    }

    void numeric_input::on_focus_gained()
    {
        m_has_focus = true;
        m_blink = 0.0f;
    }

    void numeric_input::on_focus_lost()
    {
        m_has_focus = false;
        m_is_selecting = false;
        apply();
    }

    bool numeric_input::on_mouse_down(const mouse_down_event_args& e)
    {
        if (e.button != mouse_button::primary) {
            return false;
        }

        m_mouse = e.pos;
        m_blink = 0.0f;

        // A double click selects everything, no drag after it
        m_is_selecting = e.click_count < 2;
        if (m_is_selecting) {
            m_line.set_caret_pos(m_line.caret_pos_at(m_mouse), e.modifiers.shift);
        } else {
            m_line.select_all();
        }
        return true;
    }

    bool numeric_input::on_mouse_move(const mouse_move_event_args& e)
    {
        m_mouse = e.pos;
        return m_is_selecting;
    }

    bool numeric_input::on_mouse_up(const mouse_up_event_args& e)
    {
        if (e.button != mouse_button::primary) {
            return false;
        }
        m_is_selecting = false;
        return true;
    }

    void numeric_input::on_mouse_capture_lost(const mouse_capture_lost_event_args&)
    {
        m_is_selecting = false;
    }

    bool numeric_input::on_mouse_wheel(const mouse_wheel_event_args& e)
    {
        // Without focus the wheel goes to the parents, so that a scroll_view keeps scrolling
        if (!m_has_focus || e.wheel_delta.y == 0.0f) {
            return false;
        }
        step_by(e.wheel_delta.y > 0.0f ? 1 : -1);
        return true;
    }

    bool numeric_input::on_key_down(const keyboard_key_down_event_args& e)
    {
        m_blink = 0.0f;

        if (e.key == keyboard_key::k_escape) {
            refresh();
            return true;
        }
        if (e.key == keyboard_key::k_enter) {
            apply();
            if (m_on_submit) {
                m_on_submit(*this);
            }
            return true;
        }
        return false;
    }

    bool numeric_input::on_key_press(const key_press_event_args& e)
    {
        if (!is_number_char(e.key_char)) {
            return false;
        }
        edited(m_line.insert_char(e.key_char));
        return true;
    }

    bool numeric_input::on_command(const command_event_args& e)
    {
        m_blink = 0.0f;

        const bool  extend = e.modifiers.shift;
        const int64 steps = e.modifiers.ctrl ? 10 : 1;

        switch (e.cmd) {
        case command_type::copy:
            [[fallthrough]];
        case command_type::cut:
            if (m_line.has_selection()) {
                system::application::instance().get_clipboard().set_text(m_line.selected_text());
                if (e.cmd == command_type::cut) {
                    edited(m_line.erase_selection());
                }
            }
            return true;

        case command_type::paste: {
            core::string clip;
            system::application::instance().get_clipboard().get_text(clip);

            // Spaces and line breaks around a copied number are dropped
            const auto first = clip.find_first_not_of(" \t\r\n");
            if (first == core::string::npos) {
                return true;
            }
            const auto number = clip.substr(first, clip.find_last_not_of(" \t\r\n") - first + 1);

            // All or nothing: a partly pasted text could become another number
            for (const char c : number) {
                if (!is_number_char(static_cast<unsigned char>(c))) {
                    return true;
                }
            }
            edited(m_line.insert_text(number));
            return true;
        }

        case command_type::select_all:
            m_line.select_all();
            break;
        case command_type::move_left:
            m_line.move_caret_left(extend, false);
            break;
        case command_type::move_right:
            m_line.move_caret_right(extend, false);
            break;
        case command_type::move_start:
            m_line.move_caret_home(extend, false);
            break;
        case command_type::move_end:
            m_line.move_caret_end(extend, false);
            break;

        case command_type::move_up:
            step_by(steps);
            return true;
        case command_type::move_down:
            step_by(-steps);
            return true;

        case command_type::delete_backward:
            edited(m_line.erase_backward(false));
            return true;
        case command_type::delete_forward:
            edited(m_line.erase_forward(false));
            return true;

        default:
            return false;
        }

        m_line.scroll_to_caret();
        return true;
    }

} // namespace tavros::ui
