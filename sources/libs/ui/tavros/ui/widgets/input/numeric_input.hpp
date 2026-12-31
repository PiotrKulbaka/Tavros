#pragma once

#include <tavros/ui/utils/numeric_value.hpp>
#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/widgets/display/label_edit.hpp>

namespace tavros::ui
{

    /**
     * @brief Single-line number field.
     * @details The typed text is applied on Enter and on focus loss, Escape reverts it.
     *          Up/Down and the wheel (when focused) change the value by a step, with Ctrl by 10 steps.
     */
    class numeric_input : public panel
    {
    public:
        using handler = std::function<void(numeric_input&)>;

        static constexpr size_t k_max_length = 200;

        numeric_input();
        ~numeric_input() noexcept = default;

        /// @brief Sets the value. The changed handler is not called.
        void set_value(double val);

        /// @brief Returns the last applied value.
        double value() const noexcept;

        /// @brief Sets the value from a text. Returns false if it is not a number.
        bool set_text(core::string_view utf8);

        /// @brief Returns the shown text.
        core::string_view text() const noexcept;

        void   set_range(double min, double max);
        double min() const noexcept;
        double max() const noexcept;

        void   set_step(double step) noexcept;
        double step() const noexcept;

        void  set_precision(int32 digits);
        int32 precision() const noexcept;

        void set_text_alignment(text_align align) noexcept;
        void set_font_family(core::string_view family);
        void set_font_size(float size) noexcept;
        void set_font_color(math::color32 color) noexcept;
        void set_columns(int32 columns);

        /// @brief Called when the user changes the value.
        void set_on_changed(handler h);

        /// @brief Called on Enter, after the text is applied.
        void set_on_submit(handler h);

        void on_update(update_context& ctx) override;
        void on_draw(draw_context& ctx, visual_state state) const override;

        bool supports(widget_capability capability) const noexcept override;

        void on_focus_gained() override;
        void on_focus_lost() override;

        bool on_mouse_down(const mouse_down_event_args& e) override;
        bool on_mouse_move(const mouse_move_event_args& e) override;
        bool on_mouse_up(const mouse_up_event_args& e) override;
        void on_mouse_capture_lost(const mouse_capture_lost_event_args& e) override;
        bool on_mouse_wheel(const mouse_wheel_event_args& e) override;

        bool on_key_down(const keyboard_key_down_event_args& e) override;
        bool on_key_press(const key_press_event_args& e) override;
        bool on_command(const command_event_args& e) override;

    private:
        /// @brief Applies the typed text. A wrong text is replaced with the current value.
        void apply();

        /// @brief Applies the typed text and moves the value by count steps.
        void step_by(int64 count);

        /// @brief Shows the current value.
        void refresh();

        /// @brief Takes the result of an edit operation of the line.
        void edited(bool changed);

        void notify_changed();

    private:
        label_edit    m_line;
        numeric_value m_number;

        handler m_on_changed;
        handler m_on_submit;

        math::vec2 m_mouse;
        float      m_blink = 0.0f;
        bool       m_has_focus = false;
        bool       m_is_selecting = false;
        bool       m_is_dirty = false; // The text was edited and not applied yet
        bool       m_is_wrong = false;
    };

} // namespace tavros::ui
