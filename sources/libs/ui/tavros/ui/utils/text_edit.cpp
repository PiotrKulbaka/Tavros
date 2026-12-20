#include <tavros/ui/utils/text_edit.hpp>

#include <tavros/core/utf.hpp>

#include <algorithm>

namespace tavros::ui
{
    namespace
    {
        enum class char_kind
        {
            space,
            punctuation,
            word
        };

        char_kind classify(char32 c) noexcept
        {
            if (core::is_unicode_whitespace(c)) {
                return char_kind::space;
            }

            const bool ascii_word =
                (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= U'0' && c <= U'9') || c == U'_';

            return (c < 128 && !ascii_word) ? char_kind::punctuation : char_kind::word;
        }

        size_t prev_byte(core::string_view s, size_t bytes) noexcept
        {
            if (bytes == 0) {
                return 0;
            }
            --bytes;
            while (bytes > 0 && core::is_utf8_continuation(s[bytes])) {
                --bytes;
            }
            return bytes;
        }

        size_t next_byte(core::string_view s, size_t bytes) noexcept
        {
            if (bytes >= s.size()) {
                return s.size();
            }
            ++bytes;
            while (bytes < s.size() && core::is_utf8_continuation(s[bytes])) {
                ++bytes;
            }
            return bytes;
        }

        char32 cp_at(core::string_view s, size_t bytes) noexcept
        {
            const char* next = nullptr;
            return core::extract_utf8_codepoint(s.data() + bytes, s.data() + s.size(), &next);
        }

        text_edit::cursor_t step_left(core::string_view s, text_edit::cursor_t c) noexcept
        {
            if (c.bytes_pos > 0) {
                c.bytes_pos = prev_byte(s, c.bytes_pos);
                --c.cp_pos;
            }
            return c;
        }

        text_edit::cursor_t step_right(core::string_view s, text_edit::cursor_t c) noexcept
        {
            if (c.bytes_pos < s.size()) {
                c.bytes_pos = next_byte(s, c.bytes_pos);
                ++c.cp_pos;
            }
            return c;
        }

        /// Skips spaces to the left, then the run of same-kind characters.
        text_edit::cursor_t prev_word(core::string_view s, text_edit::cursor_t c) noexcept
        {
            while (c.bytes_pos > 0 && classify(cp_at(s, prev_byte(s, c.bytes_pos))) == char_kind::space) {
                c = step_left(s, c);
            }

            if (c.bytes_pos > 0) {
                const auto kind = classify(cp_at(s, prev_byte(s, c.bytes_pos)));
                while (c.bytes_pos > 0 && classify(cp_at(s, prev_byte(s, c.bytes_pos))) == kind) {
                    c = step_left(s, c);
                }
            }

            return c;
        }

        /// Skips the run of same-kind characters to the right, then spaces.
        text_edit::cursor_t next_word(core::string_view s, text_edit::cursor_t c) noexcept
        {
            if (c.bytes_pos < s.size()) {
                const auto kind = classify(cp_at(s, c.bytes_pos));
                while (c.bytes_pos < s.size() && classify(cp_at(s, c.bytes_pos)) == kind) {
                    c = step_right(s, c);
                }
            }

            while (c.bytes_pos < s.size() && classify(cp_at(s, c.bytes_pos)) == char_kind::space) {
                c = step_right(s, c);
            }

            return c;
        }
    } // namespace

    void text_edit::set_text(core::string_view utf8)
    {
        select_all();

        if (utf8.empty()) {
            erase_selection();
        } else {
            insert_text(utf8);
        }
    }

    bool text_edit::insert_char(char32 c)
    {
        char        buffer[4];
        const char* end = core::encode_utf8_codepoint(c, buffer);
        return replace_selection({buffer, static_cast<size_t>(end - buffer)}, 1);
    }

    bool text_edit::insert_text(core::string_view utf8)
    {
        if (utf8.empty()) {
            return false;
        }

        size_t      count = 0;
        const char* it = utf8.data();
        const char* end = it + utf8.size();
        while (it < end) {
            core::extract_utf8_codepoint(it, end, &it);
            ++count;
        }

        return replace_selection(utf8, count);
    }

    bool text_edit::erase_selection()
    {
        return replace_selection({}, 0);
    }

    bool text_edit::erase_backward(bool by_word)
    {
        if (!has_selection()) {
            move_caret_left(true, by_word);
        }
        return erase_selection();
    }

    bool text_edit::erase_forward(bool by_word)
    {
        if (!has_selection()) {
            move_caret_right(true, by_word);
        }
        return erase_selection();
    }

    core::string_view text_edit::text() const noexcept
    {
        return m_text;
    }

    core::string_view text_edit::selected_text() const noexcept
    {
        const size_t begin = selection_begin_bytes();
        const size_t size = selection_end_bytes() - begin;
        return {m_text.data() + begin, size};
    }

    size_t text_edit::selection_begin_pos() const noexcept
    {
        return std::min(m_caret.cp_pos, m_anchor.cp_pos);
    }

    size_t text_edit::selection_end_pos() const noexcept
    {
        return std::max(m_caret.cp_pos, m_anchor.cp_pos);
    }

    bool text_edit::has_selection() const noexcept
    {
        return m_caret.cp_pos != m_anchor.cp_pos;
    }

    size_t text_edit::length() const noexcept
    {
        return m_length;
    }

    void text_edit::set_max_length(size_t length)
    {
        m_max_length = length;

        if (length == 0 || m_length <= length) {
            return;
        }

        const size_t bytes = core::utf8_codepoint_index_to_byte_offset(m_text, length);
        m_text.resize(bytes);
        m_length = length;

        if (m_caret.cp_pos > length) {
            m_caret = {length, bytes};
        }
        if (m_anchor.cp_pos > length) {
            m_anchor = {length, bytes};
        }
    }

    size_t text_edit::max_length() const noexcept
    {
        return m_max_length;
    }

    void text_edit::set_caret_pos(size_t pos, bool hold_anchor) noexcept
    {
        if (pos > m_length) {
            pos = m_length;
        }

        m_caret = {pos, core::utf8_codepoint_index_to_byte_offset(m_text, pos)};
        if (!hold_anchor) {
            m_anchor = m_caret;
        }
    }

    size_t text_edit::caret_pos() const noexcept
    {
        return m_caret.cp_pos;
    }

    void text_edit::move_caret_left(bool hold_anchor, bool by_word) noexcept
    {
        if (!hold_anchor && has_selection()) {
            m_caret = m_anchor = {selection_begin_pos(), selection_begin_bytes()};
            return;
        }

        m_caret = by_word ? prev_word(text(), m_caret) : step_left(text(), m_caret);
        if (!hold_anchor) {
            m_anchor = m_caret;
        }
    }

    void text_edit::move_caret_right(bool hold_anchor, bool by_word) noexcept
    {
        if (!hold_anchor && has_selection()) {
            m_caret = m_anchor = {selection_end_pos(), selection_end_bytes()};
            return;
        }

        m_caret = by_word ? next_word(text(), m_caret) : step_right(text(), m_caret);
        if (!hold_anchor) {
            m_anchor = m_caret;
        }
    }

    void text_edit::move_caret_home(bool hold_anchor, bool to_begin_text) noexcept
    {
        if (to_begin_text) {
            m_caret = {};
        } else {
            const auto s = text();
            while (m_caret.bytes_pos > 0) {
                const size_t prev = prev_byte(s, m_caret.bytes_pos);
                if (const char32 cp = cp_at(s, prev); core::is_unicode_line_break(cp)) {
                    break;
                }
                m_caret = {m_caret.cp_pos - 1, prev};
            }
        }

        if (!hold_anchor) {
            m_anchor = m_caret;
        }
    }

    void text_edit::move_caret_end(bool hold_anchor, bool to_end_text) noexcept
    {
        if (to_end_text) {
            m_caret = {m_length, m_text.size()};
        } else {
            const auto s = text();
            while (m_caret.bytes_pos < s.size()) {
                if (const char32 cp = cp_at(s, m_caret.bytes_pos); core::is_unicode_line_break(cp)) {
                    break;
                }
                m_caret = {m_caret.cp_pos + 1, next_byte(s, m_caret.bytes_pos)};
            }
        }

        if (!hold_anchor) {
            m_anchor = m_caret;
        }
    }

    void text_edit::select_all() noexcept
    {
        m_anchor = {};
        m_caret = {m_length, m_text.size()};
    }

    void text_edit::select_word_at_pos(size_t pos) noexcept
    {
        if (m_length == 0) {
            return;
        }

        if (pos >= m_length) {
            pos = m_length - 1;
        }

        const auto     s = text();
        const cursor_t at{pos, core::utf8_codepoint_index_to_byte_offset(s, pos)};
        const auto     kind = classify(cp_at(s, at.bytes_pos));

        cursor_t begin = at;
        while (begin.bytes_pos > 0 && classify(cp_at(s, prev_byte(s, begin.bytes_pos))) == kind) {
            begin = step_left(s, begin);
        }

        cursor_t end = step_right(s, at);
        while (end.bytes_pos < s.size() && classify(cp_at(s, end.bytes_pos)) == kind) {
            end = step_right(s, end);
        }

        m_anchor = begin;
        m_caret = end;
    }

    size_t text_edit::selection_begin_bytes() const noexcept
    {
        return std::min(m_caret.bytes_pos, m_anchor.bytes_pos);
    }

    size_t text_edit::selection_end_bytes() const noexcept
    {
        return std::max(m_caret.bytes_pos, m_anchor.bytes_pos);
    }

    bool text_edit::replace_selection(core::string_view utf8, size_t cp_count)
    {
        const size_t begin_cp = selection_begin_pos();
        const size_t removed = selection_end_pos() - begin_cp;
        const size_t begin_bytes = selection_begin_bytes();
        const size_t end_bytes = selection_end_bytes();

        const bool inserting = !utf8.empty();

        if (m_max_length > 0) {
            const size_t kept = m_length - removed;
            const size_t room = m_max_length > kept ? m_max_length - kept : 0;

            if (cp_count > room) {
                utf8 = {utf8.data(), core::utf8_codepoint_index_to_byte_offset(utf8, room)};
                cp_count = room;
            }
        }

        // Nothing to erase, and nothing could be inserted.
        if (utf8.empty() && (inserting || begin_bytes == end_bytes)) {
            return false;
        }

        // If the input points into our own buffer, copy it before modifying m_text.
        const std::less<const char*> lt;

        const char* buf_begin = m_text.data();
        const char* buf_end = buf_begin + m_text.size();
        const char* in_begin = utf8.data();
        const char* in_end = in_begin + utf8.size();

        const bool overlaps = !utf8.empty() && lt(in_begin, buf_end) && lt(buf_begin, in_end);

        core::string copy;
        if (overlaps) {
            copy.assign(utf8.data(), utf8.size());
            utf8 = copy;
        }

        m_text.replace(begin_bytes, end_bytes - begin_bytes, utf8.data(), utf8.size());

        m_length = m_length - removed + cp_count;

        m_caret = m_anchor = {begin_cp + cp_count, begin_bytes + utf8.size()};
        return true;
    }

} // namespace tavros::ui
