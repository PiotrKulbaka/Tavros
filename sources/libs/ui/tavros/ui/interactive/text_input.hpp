#pragma once

#include <tavros/ui/view.hpp>
#include <tavros/ui/interactive/text_edit.hpp>
#include <tavros/system/clipboard.hpp>

namespace tavros::ui
{

    struct text_input_colors
    {
        math::color32 text = 0xFFE5E1DF;
        math::color32 text_disabled = 0xFF7A736F;
        math::color32 placeholder = 0xFF8A817D;
        math::color32 selection = 0xFF6E432E;
        math::color32 selection_inactive = 0xFF4B3F3A;
        math::color32 caret = 0xFFFFFFFF;
        math::color32 focus_border = 0xFFFFA77A;
    };

    class text_input_view : public view
    {
    public:
        using text_handler = std::function<void(text_input_view*, core::string_view)>;

        text_input_view(core::string_view name);
        ~text_input_view() noexcept override = default;

        /// Shared by all text inputs, set it once at startup
        static void set_clipboard(system::text_clipboard clipboard);

        /// Does not invoke the change handler
        void              set_text(std::string_view str);
        core::string_view text() const noexcept;

        void set_placeholder(std::string_view str);
        void set_max_length(size_t length) noexcept;
        void set_font_size(float size) noexcept;
        void set_colors(const text_input_colors& colors) noexcept;
        void set_box_style(const base_style& style) noexcept;

        /// Invoked after every change made by the user
        void set_on_change(text_handler handler);

        /// Invoked when the user presses Enter
        void set_on_submit(text_handler handler);

        void       resolve(ui_context& ctx) override;
        math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
        void       update(float dt) override;
        void       draw(ui_context& ctx) override;

        void on_mouse_down(const mouse_button_event_args& e) override;
        void on_mouse_move(const mouse_move_event_args& e) override;
        void on_mouse_up(const mouse_button_event_args& e) override;
        void on_key_down(const keyboard_key_event_args& e) override;
        void on_key_up(const keyboard_key_event_args& e) override;
        void on_key_press(const key_press_event_args& e) override;
        void on_focus_gained() override;
        void on_focus_lost() override;

    protected:
        void select_all() noexcept
        {
            m_edit.select_all();
        }
        const base_style& box_style() const noexcept
        {
            return m_box_style;
        }
        const text_input_colors& colors() const noexcept
        {
            return m_colors;
        }

    private:
        void   sync_text();
        void   update_layout();
        void   update_scroll() noexcept;
        void   set_modifier(const keyboard_key_event_args& e, bool down) noexcept;
        void   copy_selection() const;
        void   notify(const text_handler& handler);
        float  caret_x(size_t index) const noexcept;
        float  to_text_x(float screen_x) const noexcept;
        size_t nearest_caret(float text_x) const noexcept;
        size_t char_at(float text_x) const noexcept;

    private:
        text_edit           m_edit;
        std::string         m_utf8;
        std::string         m_placeholder;
        std::vector<float>  m_caret_x; // x of every caret position in text space
        renderer::rich_text m_text;
        renderer::rich_text m_probe;   // text + sentinel, gives caret positions
        renderer::rich_text m_hint;
        geometry::aabb2     m_line_layout;
        text_input_colors   m_colors;
        base_style          m_box_style;
        text_handler        m_on_change;
        text_handler        m_on_submit;
        math::vec2          m_click_pos;
        float               m_font_size = 12.0f;     // pt
        float               m_line_height = 0.0f;    // px
        float               m_default_width = 0.0f;  // px
        float               m_caret_width = 1.0f;    // px
        float               m_click_distance = 0.0f; // px
        float               m_scroll = 0.0f;         // px
        float               m_blink_time = 0.0f;     // s
        float               m_since_click = 1000.0f; // s
        int                 m_click_count = 0;
        uint32              m_style_revision = 0;
        bool                m_dirty_text = true;
        bool                m_shift[2] = {}; // left, right
        bool                m_ctrl[2] = {};  // left, right
    };

} // namespace tavros::ui
