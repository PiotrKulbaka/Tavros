#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/widgets/display/label_edit.hpp>

namespace tavros::ui
{

    /**
     * @brief Text editor: a panel with a scrolled label_edit, a blinking caret, mouse and keyboard input.
     * @details Any character is accepted by default, Enter included (multiline).
     *          A single-line field overrides is_char_allowed() and rejects U'\n': Enter then submits.
     */
    class text_input : public panel
    {
    public:
        using text_handler = std::function<void(text_input&)>;

        explicit text_input();
        ~text_input() noexcept = default;

        /// @brief Replaces the text. The changed handler is called if the text changed.
        void set_text(core::string_view utf8);

        /// @brief Returns the entire text as UTF-8.
        core::string_view text() const noexcept;

        /// @brief Sets the position of the text block inside the content box.
        void set_text_alignment(text_align align) noexcept;

        /// @brief Returns the position of the text block inside the content box.
        text_align text_alignment() const noexcept;

        /// @brief Sets the font family, the font is loaded on the next draw.
        void set_font_family(core::string_view family);

        /// @brief Returns the font family.
        core::string_view font_family() const noexcept;

        /// @brief Sets the font size in points.
        void set_font_size(float size) noexcept;

        /// @brief Returns the font size in points.
        float font_size() const noexcept;

        /// @brief Returns single line height
        float line_height() const noexcept;

        /// @brief Returns max signgle glyph width
        float cell_width() const noexcept;

        /// @brief Sets the text color.
        void set_font_color(math::color32 color) noexcept;

        /// @brief Returns the text color.
        math::color32 font_color() const noexcept;

        /// @brief Enables or disables word wrapping by the width of the content box.
        void set_word_wrap(bool enabled) noexcept;

        /// @brief Returns true if word wrapping is enabled.
        bool word_wrap() const noexcept;

        /**
         * @brief Sets the hint text shown while the field is empty.
         * @param utf8 Hint text. An empty string shows nothing.
         */
        void set_placeholder(core::string_view utf8);

        /// @brief Returns the hint text.
        core::string_view placeholder() const noexcept;

        /// @brief Returns the hint label, e.g. to change its font or color.
        ui::label& placeholder_label() noexcept;

        /// @brief Returns the hint label.
        const ui::label& placeholder_label() const noexcept;

        /// @brief Sets the maximum text length in code points. Zero means unlimited.
        void set_max_length(size_t length);

        /// @brief Returns the text length in Unicode code points.
        size_t length() const noexcept;

        /// @brief Visible rows, zero means the height follows the text.
        void set_rows(int32 rows);

        /// @brief Visible columns, zero means the default width.
        void set_columns(int32 columns);

        /// @brief Called after every change of the text.
        void set_on_changed(text_handler handler);

        /// @brief Called on Enter when is_char_allowed(U'\n') is false.
        void set_on_submit(text_handler handler);

        void on_update(update_context& ctx) override;
        void on_draw(draw_context& ctx, visual_state state) const override;

        bool supports(widget_capability capability) const noexcept override;

        void on_focus_gained() override;
        void on_focus_lost() override;

        bool on_mouse_down(const mouse_down_event_args& e) override;
        bool on_mouse_move(const mouse_move_event_args& e) override;
        bool on_mouse_up(const mouse_up_event_args& e) override;
        void on_mouse_capture_lost(const mouse_capture_lost_event_args& e) override;

        bool on_key_down(const keyboard_key_down_event_args& e) override;
        bool on_key_press(const key_press_event_args& e) override;
        bool on_command(const command_event_args& e) override;

    protected:
        /// @brief Tells whether a character may be typed, pasted or set. Accepts everything by default.
        virtual bool is_char_allowed(char32 c) const noexcept;

    private:
        /// @brief Normalizes line breaks and drops characters that are invalid, control or not allowed.
        core::string filtered(core::string_view utf8) const;

        /// @brief Restarts the caret blinking and calls the changed handler if the text changed.
        void commit(bool changed);

        /// @brief Extends the selection to the word under the mouse, united with the initially selected one.
        void select_words_to_mouse();

    private:
        label_edit m_line;
        ui::label  m_placeholder;

        text_handler m_on_changed;
        text_handler m_on_submit;

        math::vec2 m_mouse;
        size_t     m_word_begin = 0;
        size_t     m_word_end = 0;
        float      m_blink = 0.0f;
        bool       m_has_focus = false;
        bool       m_is_selecting = false;
        bool       m_by_word = false;
    };

} // namespace tavros::ui
