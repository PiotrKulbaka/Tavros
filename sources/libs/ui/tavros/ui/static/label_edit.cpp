#include <tavros/ui/static/label_edit.hpp>

namespace tavros::ui
{

    namespace
    {
        /// Returns the new scroll offset of one axis.
        /// c0, c1: the caret range relative to the start of the text.
        float fit_scroll(float offset, float box_size, float text_size, float c0, float c1) noexcept
        {
            const float extent = std::max(text_size, c1);
            if (extent <= box_size) {
                return 0.0f;
            }

            offset = std::clamp(offset, box_size - extent, 0.0f);

            if (c0 + offset < 0.0f) {
                offset = -c0;
            } else if (c1 + offset > box_size) {
                offset = box_size - c1;
            }
            return offset;
        }

        /// First index in [lo, hi) for which pred is false (pred must be true on a prefix of the range).
        template<class Pred>
        size_t partition_point_index(size_t lo, size_t hi, Pred pred) noexcept
        {
            while (lo < hi) {
                const size_t mid = lo + (hi - lo) / 2;
                if (pred(mid)) {
                    lo = mid + 1;
                } else {
                    hi = mid;
                }
            }
            return lo;
        }

        /// The right edge of the glyph. `g` is a view with glyph_c and position2d_c.
        template<class View>
        float right_edge(const View& g, size_t i) noexcept
        {
            return g.template component_at<const renderer::position2d_c>(i).value.x
                 + g.template component_at<const renderer::glyph_c>(i).step_x;
        }

        const renderer::text_line_c& line_at(const label_edit& e, size_t i) noexcept
        {
            return e.lines().view<const renderer::text_line_c>().component_at<const renderer::text_line_c>(i);
        }

        /// The cell of a caret position: the line it is on, X and the glyph width (0 for the end of the text).
        /// Requires a non-empty line list.
        struct pos_cell
        {
            const renderer::text_line_c* line;
            float                        x;
            float                        w;
        };

        pos_cell cell_at(const label_edit& e, size_t pos) noexcept
        {
            const size_t count = e.glyphs().size();

            // The end of the text lives on the last line (an empty one if the text ends with a line break)
            const size_t li = pos < count ? static_cast<size_t>(e.line_index_of_glyph(pos)) : e.lines().size() - 1;
            const auto&  line = line_at(e, li);
            const auto   g = e.glyphs().view<const renderer::glyph_c, const renderer::position2d_c>();

            if (pos < count) {
                return {&line, g.component_at<const renderer::position2d_c>(pos).value.x, g.component_at<const renderer::glyph_c>(pos).step_x};
            }
            if (line.glyph_count > 0) {
                return {&line, right_edge(g, line.first_glyph_index + line.glyph_count - 1), 0.0f};
            }
            return {&line, line.x, 0.0f};
        }
    } // namespace

    label_edit::label_edit(core::string_view name)
        : label(name)
        , m_selection_color(k_label_edit_default_selection_color)
        , m_rows(0)
        , m_columns(0)
        , m_goal_x(-1.0f)
    {
        set_word_wrap(false);
    }

    void label_edit::set_selection_color(math::color32 color) noexcept
    {
        m_selection_color = color;
    }

    math::color32 label_edit::selection_color() const noexcept
    {
        return m_selection_color;
    }

    void label_edit::set_rows(size_t rows)
    {
        if (m_rows == rows) {
            return;
        }
        m_rows = rows;
        invalidate_layout();
    }

    size_t label_edit::rows() const noexcept
    {
        return m_rows;
    }

    void label_edit::set_columns(size_t columns)
    {
        if (m_columns == columns) {
            return;
        }
        m_columns = columns;
        invalidate_layout();
    }

    size_t label_edit::columns() const noexcept
    {
        return m_columns;
    }

    bool label_edit::insert_char(char32 c)
    {
        return finish_edit(editor().insert_char(c));
    }

    bool label_edit::insert_text(core::string_view utf8)
    {
        return finish_edit(editor().insert_text(utf8));
    }

    bool label_edit::erase_selection()
    {
        return finish_edit(editor().erase_selection());
    }

    bool label_edit::erase_backward(bool by_word)
    {
        return finish_edit(editor().erase_backward(by_word));
    }

    bool label_edit::erase_forward(bool by_word)
    {
        return finish_edit(editor().erase_forward(by_word));
    }

    size_t label_edit::length() const noexcept
    {
        return editor().length();
    }

    void label_edit::set_max_length(size_t length)
    {
        const auto before = editor().length();
        editor().set_max_length(length);
        finish_edit(editor().length() != before);
    }

    size_t label_edit::max_length() const noexcept
    {
        return editor().max_length();
    }

    bool label_edit::has_selection() const noexcept
    {
        return editor().has_selection();
    }

    core::string_view label_edit::selected_text() const noexcept
    {
        return editor().selected_text();
    }

    size_t label_edit::selection_begin_pos() const noexcept
    {
        return editor().selection_begin_pos();
    }

    size_t label_edit::selection_end_pos() const noexcept
    {
        return editor().selection_end_pos();
    }

    void label_edit::select_all() noexcept
    {
        reset_goal_x();
        editor().select_all();
    }

    void label_edit::select_word_at_pos(size_t pos) noexcept
    {
        reset_goal_x();
        editor().select_word_at_pos(pos);
    }

    void label_edit::set_caret_pos(size_t pos, bool hold_anchor) noexcept
    {
        reset_goal_x();
        editor().set_caret_pos(pos, hold_anchor);
    }

    size_t label_edit::caret_pos() const noexcept
    {
        return editor().caret_pos();
    }

    geometry::aabb2 label_edit::caret_box() const noexcept
    {
        const auto origin = text_origin();
        if (lines().size() == 0) {
            return geometry::aabb2(origin.x, origin.y, origin.x, origin.y + line_height());
        }

        const auto  c = cell_at(*this, caret_pos());
        const float x = origin.x + c.x;
        return geometry::aabb2(x, origin.y + c.line->top(), x, origin.y + c.line->bottom());
    }

    void label_edit::move_caret_left(bool hold_anchor, bool by_word) noexcept
    {
        reset_goal_x();
        editor().move_caret_left(hold_anchor, by_word);
    }

    void label_edit::move_caret_right(bool hold_anchor, bool by_word) noexcept
    {
        reset_goal_x();
        editor().move_caret_right(hold_anchor, by_word);
    }

    void label_edit::move_caret_up(bool hold_anchor) noexcept
    {
        move_caret_vertical(-1, hold_anchor);
    }

    void label_edit::move_caret_down(bool hold_anchor) noexcept
    {
        move_caret_vertical(1, hold_anchor);
    }

    void label_edit::move_caret_home(bool hold_anchor, bool to_begin_text) noexcept
    {
        reset_goal_x();
        editor().move_caret_home(hold_anchor, to_begin_text);
    }

    void label_edit::move_caret_end(bool hold_anchor, bool to_end_text) noexcept
    {
        reset_goal_x();
        editor().move_caret_end(hold_anchor, to_end_text);
    }

    ssize_t label_edit::glyph_index_at(math::vec2 p) const noexcept
    {
        const size_t line_count = lines().size();
        if (line_count == 0 || glyphs().size() == 0) {
            return -1;
        }

        const auto local = p - text_origin();
        const auto line_view = lines().view<const renderer::text_line_c>();
        const auto pos_view = glyphs().view<const renderer::position2d_c>();

        auto line = [&](size_t i) -> const renderer::text_line_c& {
            return line_view.component_at<const renderer::text_line_c>(i);
        };

        // 1. Line: the first line whose bottom is not above the point (lines go top to bottom).
        size_t li = partition_point_index(0, line_count, [&](size_t i) { return line(i).bottom() < local.y; });

        if (li == line_count) {
            li = line_count - 1; // below the text
        } else if (li > 0 && local.y < line(li).top()) {
            // In the gap between two lines: take the nearer one
            if (local.y - line(li - 1).bottom() <= line(li).top() - local.y) {
                --li;
            }
        }
        // Above the text: li == 0, nothing to do

        // 2. Glyph: the last glyph of the line that starts at or before the point.
        const size_t first = line(li).first_glyph_index;
        const size_t count = line(li).glyph_count;
        if (count == 0) {
            return -1;
        }

        const size_t lo = partition_point_index(first, first + count, [&](size_t i) {
            return pos_view.component_at<const renderer::position2d_c>(i).value.x <= local.x;
        });

        // lo == first: the point is left of the line, take the first glyph.
        // lo == first + count: the point is right of the line, take the last glyph.
        return static_cast<ssize_t>(lo == first ? first : lo - 1);
    }

    ssize_t label_edit::caret_pos_at(math::vec2 p) const noexcept
    {
        const ssize_t index = glyph_index_at(p);
        if (index < 0) {
            return -1;
        }

        const size_t i = static_cast<size_t>(index);
        const auto   g = glyphs().view<const renderer::glyph_c, const renderer::position2d_c>();
        const auto&  glyph = g.component_at<const renderer::glyph_c>(i);
        const float  mid = g.component_at<const renderer::position2d_c>(i).value.x + glyph.step_x * 0.5f;

        if (core::is_unicode_line_break(glyph.codepoint)) {
            return i;
        }
        return p.x - text_origin().x >= mid ? i + 1 : i;
    }

    ssize_t label_edit::line_index_of_glyph(size_t glyph_index) const noexcept
    {
        if (glyph_index >= glyphs().size() || lines().size() == 0) {
            return -1;
        }

        const auto line_view = lines().view<const renderer::text_line_c>();

        // The first line whose first glyph is after the index; the line before it contains the glyph.
        const size_t lo = partition_point_index(0, lines().size(), [&](size_t i) {
            return line_view.component_at<const renderer::text_line_c>(i).first_glyph_index <= glyph_index;
        });

        // The lines cover the whole glyph range starting at glyph 0, so lo >= 1 here.
        return static_cast<ssize_t>(lo - 1);
    }

    void label_edit::scroll_to_line(size_t line_index) noexcept
    {
        if (line_index >= lines().size()) {
            return;
        }

        const auto& line = line_at(*this, line_index);
        const auto  bounds = text_bounds();
        auto        offset = origin_offset();

        // Relative to the start of the text block
        offset.y = fit_scroll(offset.y, content_box().size().y, bounds.size().y, line.top() - bounds.min.y, line.bottom() - bounds.min.y);
        set_origin_offset(offset);
    }

    void label_edit::scroll_to_pos(size_t pos) noexcept
    {
        if (lines().size() == 0) {
            return; // empty text: nothing to scroll to
        }

        const auto c = cell_at(*this, pos);
        const auto bounds = text_bounds();
        const auto box = content_box().size();
        const auto offset = origin_offset();

        set_origin_offset(
            math::vec2(
                fit_scroll(offset.x, box.x, bounds.size().x, c.x - bounds.min.x, c.x + c.w - bounds.min.x),
                fit_scroll(offset.y, box.y, bounds.size().y, c.line->top() - bounds.min.y, c.line->bottom() - bounds.min.y)
            )
        );
    }

    void label_edit::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        if (has_selection()) {
            draw_selection(ctx);
        }

        label::draw(ctx, state);

        if (state.has_flag(visual_state::debug_show_info)) {
            // clang-format off
            const auto total_selected = selection_end_pos() - selection_begin_pos();
            const auto line_index = line_index_of_glyph(caret_pos());
            ssize_t column_index = -1;
            if (line_index >= 0) {
                column_index = caret_pos() - static_cast<ssize_t>(line_at(*this, line_index).first_glyph_index);
            }

            ctx.overlay().header("Label edit").ln()
                .label("Has selection:").val(has_selection())
                    .text("; Begin pos: ").val(selection_begin_pos())
                    .text("; End pos: ").val(selection_end_pos())
                    .text("; Total selected: ").val(total_selected).ln()
                .label("Length: ").val(length()).text("; Max length: ").val(max_length());
            if (max_length() == 0) {
                ctx.overlay().text(" UNLIMITED");
            }
            ctx.overlay().ln()
                .label("Caret:")
                    .text("Line: ").val(line_index)
                    .text("; Column: ").val(column_index)
                    .text("X goal: ").val(m_goal_x).ln(2);
            // clang-format on
        }
    }

    math::vec2 label_edit::measure_content(ui_context& ctx, math::vec2 content_avail) noexcept
    {
        if (m_columns > 0) {
            if (const float w = static_cast<float>(m_columns) * cell_width(); w > 0.0f) {
                content_avail.x = w;
            }
        }

        auto size = label::measure_content(ctx, content_avail);

        if (m_columns > 0) {
            size.x = static_cast<float>(m_columns) * cell_width();
        }
        if (m_rows > 0) {
            size.y = static_cast<float>(m_rows) * line_height();
        }
        return size;
    }

    void label_edit::draw_selection(ui_context& ctx)
    {
        const auto&  lines = this->lines();
        const size_t glyph_count = glyphs().size();

        // The selection is [begin, end) in glyph indices, one glyph per code point.
        const size_t sel_begin = std::min<size_t>(selection_begin_pos(), glyph_count);
        const size_t sel_end = std::min<size_t>(selection_end_pos(), glyph_count);
        if (sel_begin >= sel_end || lines.size() == 0) {
            return;
        }

        const auto line_view = lines.view<const renderer::text_line_c>();
        const auto g = glyphs().view<const renderer::glyph_c, const renderer::position2d_c>();

        const size_t first_line = static_cast<size_t>(line_index_of_glyph(sel_begin));
        const size_t last_line = static_cast<size_t>(line_index_of_glyph(sel_end - 1));

        const auto origin = text_origin();
        const auto bb = border_box();

        auto& r = ctx.ui_renderer();
        r.push_scissor_rect(bb);

        for (size_t li = first_line; li <= last_line; ++li) {
            const auto& line = line_view.component_at<const renderer::text_line_c>(li);

            // The part of the selection that belongs to this line
            const size_t line_end = line.first_glyph_index + line.glyph_count;
            const size_t from = std::max(sel_begin, line.first_glyph_index);
            const size_t to = std::min(sel_end, line_end); // exclusive
            if (from >= to) {
                continue;
            }

            const float top = origin.y + line.top();
            const float bottom = origin.y + line.bottom();
            if (top >= bb.max.y) {
                break; // the lines go top to bottom, nothing visible is left
            }
            if (bottom <= bb.min.y) {
                continue;
            }

            const float x_left = g.component_at<const renderer::position2d_c>(from).value.x;
            const float x_right = to < line_end
                                    ? g.component_at<const renderer::position2d_c>(to).value.x
                                    : right_edge(g, to - 1); // the selection reaches the end of the line

            r.quad(geometry::aabb2(origin.x + x_left, top, origin.x + x_right, bottom))
                .fill_color(m_selection_color)
                .draw();
        }

        r.pop_scissor_rect();
    }

    void label_edit::move_caret_vertical(int dir, bool hold_anchor) noexcept
    {
        const size_t line_count = lines().size();
        if (line_count == 0) {
            return;
        }

        const size_t glyph_count = glyphs().size();
        const size_t pos = editor().caret_pos();

        // The X is remembered only at the start of a series of up/down moves
        if (m_goal_x < 0.0f) {
            m_goal_x = std::max(0.0f, cell_at(*this, pos).x);
        }

        // The end of the text lives on the last line
        const ssize_t cur = pos < glyph_count ? line_index_of_glyph(pos) : static_cast<ssize_t>(line_count) - 1;
        const ssize_t target = cur + dir;

        // No line above or below: go to the edge of the text (the goal X is kept)
        if (target < 0) {
            editor().move_caret_home(hold_anchor, true);
            return;
        }
        if (target >= static_cast<ssize_t>(line_count)) {
            editor().move_caret_end(hold_anchor, true);
            return;
        }

        const auto& line = line_at(*this, static_cast<size_t>(target));

        // An empty line is only possible at the end of the text (it follows a line break)
        if (line.glyph_count == 0) {
            editor().set_caret_pos(glyph_count, hold_anchor);
            return;
        }

        // X is the saved goal, Y is the center of the target line
        const auto  origin = text_origin();
        const float y = origin.y + (line.top() + line.bottom()) * 0.5f;

        if (const ssize_t p = caret_pos_at({origin.x + m_goal_x, y}); p >= 0) {
            editor().set_caret_pos(static_cast<size_t>(p), hold_anchor);
        }
    }

    void label_edit::reset_goal_x() noexcept
    {
        m_goal_x = -1.0f;
    }

    bool label_edit::finish_edit(bool changed)
    {
        reset_goal_x();
        return commit_edit(changed);
    }

} // namespace tavros::ui
