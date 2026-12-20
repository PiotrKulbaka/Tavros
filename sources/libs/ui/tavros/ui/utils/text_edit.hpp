#pragma once

#include <tavros/core/string.hpp>

namespace tavros::ui
{

    /**
     * @brief Single-line UTF-8 text editor with caret and selection support.
     */
    class text_edit
    {
    public:
        text_edit() noexcept = default;
        ~text_edit() noexcept = default;

        /**
         * @brief Replaces the entire text and moves the caret to the end.
         * @param utf8 New text.
         */
        void set_text(core::string_view utf8);

        /**
         * @brief Inserts a Unicode character, replacing the current selection.
         * @param c Unicode code point.
         * @return True if the text was modified.
         */
        bool insert_char(char32 c);

        /**
         * @brief Inserts UTF-8 text, replacing the current selection.
         * @param utf8 Text to insert.
         * @return True if the text was modified.
         */
        bool insert_text(core::string_view utf8);

        /**
         * @brief Erases the current selection.
         * @return True if the text was modified.
         */
        bool erase_selection();

        /**
         * @brief Deletes the character or word before the caret.
         * @param by_word If true, deletes the preceding word.
         * @return True if the text was modified.
         */
        bool erase_backward(bool by_word = false);

        /**
         * @brief Deletes the character or word after the caret.
         * @param by_word If true, deletes the following word.
         * @return True if the text was modified.
         */
        bool erase_forward(bool by_word = false);

        /// @brief Returns the entire text as UTF-8.
        core::string_view text() const noexcept;

        /// @brief Returns the selected text as UTF-8.
        core::string_view selected_text() const noexcept;

        /// @brief Returns the selection start position in code points.
        size_t selection_begin_pos() const noexcept;

        /// @brief Returns the selection end position in code points.
        size_t selection_end_pos() const noexcept;

        /// @brief Returns true if any text is selected.
        bool has_selection() const noexcept;

        /// @brief Returns the text length in Unicode code points.
        size_t length() const noexcept;

        /**
         * @brief Sets the maximum text length in code points.
         * @param length Maximum length. Zero means unlimited.
         */
        void set_max_length(size_t length);

        /// @brief Returns the maximum text length. Zero means unlimited.
        size_t max_length() const noexcept;

        /**
         * @brief Sets the caret position.
         * @param pos Position in code points.
         * @param hold_anchor If true, preserves the selection anchor.
         */
        void set_caret_pos(size_t pos, bool hold_anchor = false) noexcept;

        /// @brief Returns the caret position in code points.
        size_t caret_pos() const noexcept;

        /**
         * @brief Moves the caret one character or word to the left.
         * @param hold_anchor If true, extends the selection.
         * @param by_word If true, moves by word.
         */
        void move_caret_left(bool hold_anchor = false, bool by_word = false) noexcept;

        /**
         * @brief Moves the caret one character or word to the right.
         * @param hold_anchor If true, extends the selection.
         * @param by_word If true, moves by word.
         */
        void move_caret_right(bool hold_anchor = false, bool by_word = false) noexcept;

        /**
         * @brief Moves the caret to the beginning of the current line or the text.
         * @param hold_anchor If true, extends the selection instead of moving the anchor.
         * @param to_begin_text If true, moves the caret to the beginning of the entire text.
         */
        void move_caret_home(bool hold_anchor = false, bool to_begin_text = false) noexcept;

        /**
         * @brief Moves the caret to the end of the current line or the text.
         * @param hold_anchor If true, extends the selection instead of moving the anchor.
         * @param to_end_text If true, moves the caret to the end of the entire text.
         */
        void move_caret_end(bool hold_anchor = false, bool to_end_text = false) noexcept;

        /// @brief Selects the entire text.
        void select_all() noexcept;

        /**
         * @brief Selects the word at the specified position.
         * @param pos Position in code points.
         */
        void select_word_at_pos(size_t pos) noexcept;

    public:
        struct cursor_t
        {
            size_t cp_pos = 0;
            size_t bytes_pos = 0;
        };

    private:
        size_t selection_begin_bytes() const noexcept;
        size_t selection_end_bytes() const noexcept;
        bool   replace_selection(core::string_view utf8, size_t cp_count);

    private:
        core::string m_text;
        size_t       m_length = 0;
        size_t       m_max_length = 0;
        cursor_t     m_caret;
        cursor_t     m_anchor;
    };

} // namespace tavros::ui
