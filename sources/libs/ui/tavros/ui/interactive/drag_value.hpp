// #pragma once
//
// #include <tavros/ui/interactive/numeric_value.hpp>
// #include <tavros/ui/interactive/text_input.hpp>
//
// namespace tavros::ui
//{
//
//     /**
//      * @brief Number edited by horizontal dragging. A click without dragging switches to text editing.
//      * @details Text editing is inherited from text_input_view.
//      */
//     class drag_value_view : public text_input_view
//     {
//     public:
//         using value_handler = std::function<void(drag_value_view*, double)>;
//
//         drag_value_view(core::string_view name);
//         ~drag_value_view() noexcept override = default;
//
//         /// Does not invoke the change handler, may be called every frame
//         void   set_value(double value) noexcept;
//         double value() const noexcept;
//
//         void set_range(double min, double max) noexcept;
//         void set_precision(int digits) noexcept;
//         void set_step(double step) noexcept;   // arrow keys and Ctrl snapping
//         void set_speed(double speed) noexcept; // value units per pixel of dragging
//
//         /// Optional caption on the left side, for example "X"
//         void set_label(std::string_view label);
//         void set_label_color(math::color32 color) noexcept;
//
//         void set_font_size(float size) noexcept;
//
//         /// Invoked after every change made by the user
//         void set_on_change(value_handler handler);
//
//         math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
//         void       draw(ui_context& ctx, core::flags<visual_state> inherited) override;
//         bool       accepts_pointer() const noexcept override
//         {
//             return true;
//         }
//         bool on_mouse_down(const mouse_down_event_args& e) override;
//         bool on_mouse_move(const mouse_move_event_args& e) override;
//         bool on_mouse_up(const mouse_up_event_args& e) override;
//         bool on_key_down(const keyboard_key_down_event_args& e) override;
//         bool on_key_up(const keyboard_key_up_event_args& e) override;
//         bool on_key_press(const key_press_event_args& e) override;
//         void on_focus_lost() override;
//
//     private:
//         void begin_edit();
//         void commit_edit();
//         void notify();
//
//     private:
//         numeric_value       m_number;
//         value_handler       m_on_value_change;
//         std::string         m_label;
//         std::string         m_shown;       // formatted value in m_value_text
//         std::string         m_edit_source; // text at the beginning of editing
//         renderer::rich_text m_label_text;
//         renderer::rich_text m_value_text;
//         math::color32       m_label_color = 0xFFA8A09D;
//         math::vec2          m_press_pos;
//         double              m_speed = 0.01;
//         double              m_drag_value = 0.0;      // not rounded, so slow dragging accumulates
//         float               m_last_x = 0.0f;
//         float               m_font_size = 12.0f;     // pt
//         float               m_line_height = 0.0f;    // px
//         float               m_default_width = 0.0f;  // px
//         float               m_drag_threshold = 0.0f; // px
//         uint32              m_style_revision = 0;
//         bool                m_dirty_label = true;
//         bool                m_dirty_value = true;
//         bool                m_editing = false;
//         bool                m_dragging = false;
//         bool                m_shift[2] = {}; // left, right
//         bool                m_ctrl[2] = {};  // left, right
//         bool                m_is_clicked = false;
//     };
//
// } // namespace tavros::ui
