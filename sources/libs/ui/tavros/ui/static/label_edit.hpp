#pragma once

#include <tavros/ui/static/label.hpp>

namespace tavros::ui
{

    /**
     * @brief Static label with programmatic text editing.
     *
     * @details Not an interactive widget: it does not react to mouse or keyboard and does not
     *          draw a caret. It exposes the editing operations of text_edit and keeps the label
     *          layout in sync with the changes. The selection is drawn under the text.
     */
    class label_edit : public label
    {
    public:
        explicit label_edit(core::string_view name);
        ~label_edit() noexcept override = default;

        // ---------------- Appearance ----------------

        /// @brief Sets the selection fill color.
        void set_selection_color(math::color32 color) noexcept;

        /// @brief Returns the selection fill color.
        math::color32 selection_color() const noexcept;

        /// @brief Sets the number of visible text rows, zero means the height follows the text.
        void set_rows(size_t rows);

        /// @brief Returns the number of visible rows, zero means not set.
        size_t rows() const noexcept;

        /// @brief Sets the number of visible columns (font cells), zero means the width follows the text.
        void set_columns(size_t columns);

        /// @brief Returns the number of visible columns, zero means not set.
        size_t columns() const noexcept;

        // ---------------- Editing ----------------

        /// @brief Inserts a Unicode character, replacing the current selection.
        bool insert_char(char32 c);

        /// @brief Inserts UTF-8 text, replacing the current selection.
        bool insert_text(core::string_view utf8);

        /// @brief Erases the current selection.
        bool erase_selection();

        /// @brief Deletes the character or word before the caret.
        bool erase_backward(bool by_word = false);

        /// @brief Deletes the character or word after the caret.
        bool erase_forward(bool by_word = false);

        // ---------------- Length ----------------

        /// @brief Returns the text length in Unicode code points.
        size_t length() const noexcept;

        /// @brief Sets the maximum text length in code points. Zero means unlimited.
        void set_max_length(size_t length);

        /// @brief Returns the maximum text length. Zero means unlimited.
        size_t max_length() const noexcept;

        // ---------------- Selection ----------------

        /// @brief Returns true if any text is selected.
        bool has_selection() const noexcept;

        /// @brief Returns the selected text as UTF-8.
        core::string_view selected_text() const noexcept;

        /// @brief Returns the selection start position in code points.
        size_t selection_begin_pos() const noexcept;

        /// @brief Returns the selection end position in code points.
        size_t selection_end_pos() const noexcept;

        /// @brief Selects the entire text.
        void select_all() noexcept;

        /// @brief Selects the word at the specified position.
        void select_word_at_pos(size_t pos) noexcept;

        // ---------------- Caret ----------------

        /// @brief Sets the caret position in code points.
        void set_caret_pos(size_t pos, bool hold_anchor = false) noexcept;

        /// @brief Returns the caret position in code points.
        size_t caret_pos() const noexcept;

        /**
         * @brief Returns the caret rectangle in screen space (valid after the layout).
         * @return A zero-width rectangle at the caret position, as high as the line it is on.
         */
        geometry::aabb2 caret_box() const noexcept;

        /// @brief Moves the caret one character or word to the left.
        void move_caret_left(bool hold_anchor = false, bool by_word = false) noexcept;

        /// @brief Moves the caret one character or word to the right.
        void move_caret_right(bool hold_anchor = false, bool by_word = false) noexcept;

        /**
         * @brief Moves the caret one line up.
         * @param hold_anchor If true, extends the selection.
         * @details The horizontal position is remembered on the first call of a series of
         *          move_caret_up/down calls and kept while the series goes on, so the caret
         *          returns to the same X after passing through a shorter line. Any other
         *          caret movement, selection change or text edit forgets it.
         *          On the first line the caret goes to the beginning of the text.
         *          Works on the laid out text.
         */
        void move_caret_up(bool hold_anchor = false) noexcept;

        /**
         * @brief Moves the caret one line down.
         * @param hold_anchor If true, extends the selection.
         * @details Keeps the horizontal position like move_caret_up().
         *          On the last line the caret goes to the end of the text.
         *          Works on the laid out text.
         */
        void move_caret_down(bool hold_anchor = false) noexcept;

        /**
         * @brief Moves the caret to the beginning of the current line or the text.
         * @param hold_anchor If true, extends the selection.
         * @param to_begin_text If true, moves the caret to the beginning of the entire text.
         */
        void move_caret_home(bool hold_anchor = false, bool to_begin_text = false) noexcept;

        /**
         * @brief Moves the caret to the end of the current line or the text.
         * @param hold_anchor If true, extends the selection.
         * @param to_end_text If true, moves the caret to the end of the entire text.
         */
        void move_caret_end(bool hold_anchor = false, bool to_end_text = false) noexcept;

        // ---------------- Hit testing ----------------

        /**
         * @brief Returns the index of the glyph under the point.
         * @param p Point in UI space.
         * @return Glyph index, or -1 if there is no text. A point outside the text is clamped:
         *         the nearest line is chosen by Y, then the glyph by X only.
         */
        ssize_t glyph_index_at(math::vec2 p) const noexcept;

        /**
         * @brief Returns the caret position nearest to the point.
         * @param p Point in UI space.
         * @return Caret position in code points: the glyph index, or the next one if the point is
         *         in the right half of the glyph. A line break is never passed.
         *         -1 if there is no glyph under the point (see glyph_index_at()).
         */
        ssize_t caret_pos_at(math::vec2 p) const noexcept;

        /**
         * @brief Returns the index of the line that contains the glyph.
         * @param glyph_index Glyph index.
         * @return Line index, or -1 if there is no such glyph.
         */
        ssize_t line_index_of_glyph(size_t glyph_index) const noexcept;

        // ---------------- Scrolling ----------------

        /**
         * @brief Scrolls the text vertically so that the whole line is inside the content box.
         * @param line_index Line index. Does nothing if there is no such line.
         * @details If the line is higher than the box, its top edge is aligned with the top of the box.
         *          The horizontal offset is not changed. No empty space is left after the end of the text.
         *          Works on the laid out text, call it in draw().
         */
        void scroll_to_line(size_t line_index) noexcept;

        /**
         * @brief Scrolls the text so that the cell of the glyph is inside the content box.
         * @param pos Glyph index, a value >= the glyph count means the end of the text.
         * @details Both axes are adjusted. Works on the laid out text, call it in draw().
         */
        void scroll_to_pos(size_t pos) noexcept;

        /// @brief Sets the offset of the text block, e.g. for scrolling. Applied while drawing.
        using label::set_origin_offset;

        /// @brief Returns the offset of the text block.
        using label::origin_offset;

        // ---------------- Layout info ----------------

        /// @brief Read only glyphs of the laid out text (valid after the layout).
        using label::glyphs;

        /// @brief Read only lines of the laid out text (valid after the layout).
        using label::lines;

        /// @brief Returns text bounding box.
        using label::text_bounds;

        /// @brief Screen position of the glyph coordinate (0, 0), alignment and origin offset included.
        using label::text_origin;

        // ---------------- Drawing ----------------

        /// @brief Draws the selection under the text, then the label.
        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    protected:
        /// @brief Measures the text: the wrap width is the width of the content box if word wrapping is enabled.
        math::vec2 measure_content(ui_context& ctx, math::vec2 content_avail) noexcept override;

    private:
        /// @brief Draws one rectangle per selected line, stops after the last visible one.
        void draw_selection(ui_context& ctx);

        /// @brief Moves the caret one line up (dir < 0) or down (dir > 0), keeping the goal X.
        void move_caret_vertical(int dir, bool hold_anchor) noexcept;

        /// @brief Forgets the remembered X of the vertical movement.
        void reset_goal_x() noexcept;

        /// @brief Forgets the goal X, then syncs the label with the edit.
        bool finish_edit(bool changed);

    private:
        math::color32 m_selection_color;
        size_t        m_rows;
        size_t        m_columns;
        float         m_goal_x; ///< X of the caret
    };

} // namespace tavros::ui