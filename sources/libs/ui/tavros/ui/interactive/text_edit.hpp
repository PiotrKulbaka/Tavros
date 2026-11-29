#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace tavros::ui
{

    /**
     * @brief Single line text editing logic: text, caret and selection.
     * @details Positions are measured in code points. Knows nothing about rendering and input.
     */
    class text_edit
    {
    public:
        /// Replaces the whole text, moves the caret to the end
        void set_text(std::string_view utf8)
        {
            m_text.clear();
            m_caret = m_anchor = 0;
            insert(utf8);
        }

        std::string text() const
        {
            return encode(m_text);
        }

        std::string selected_text() const
        {
            return encode(std::u32string_view(m_text).substr(selection_begin(), selection_end() - selection_begin()));
        }

        size_t size() const noexcept
        {
            return m_text.size();
        }

        size_t caret() const noexcept
        {
            return m_caret;
        }

        bool has_selection() const noexcept
        {
            return m_caret != m_anchor;
        }

        size_t selection_begin() const noexcept
        {
            return std::min(m_caret, m_anchor);
        }

        size_t selection_end() const noexcept
        {
            return std::max(m_caret, m_anchor);
        }

        /// 0 means unlimited. Applies to further insertions.
        void set_max_length(size_t length) noexcept
        {
            m_max_length = length;
        }

        void set_caret(size_t pos, bool select) noexcept
        {
            m_caret = std::min(pos, m_text.size());
            if (!select) {
                m_anchor = m_caret;
            }
        }

        void move_left(bool select, bool word) noexcept
        {
            if (!select && has_selection()) {
                set_caret(selection_begin(), false);
            } else if (m_caret > 0) {
                set_caret(word ? prev_word(m_caret) : m_caret - 1, select);
            } else {
                set_caret(0, select);
            }
        }

        void move_right(bool select, bool word) noexcept
        {
            if (!select && has_selection()) {
                set_caret(selection_end(), false);
            } else {
                set_caret(word ? next_word(m_caret) : m_caret + 1, select);
            }
        }

        void move_home(bool select) noexcept
        {
            set_caret(0, select);
        }

        void move_end(bool select) noexcept
        {
            set_caret(m_text.size(), select);
        }

        void select_all() noexcept
        {
            m_anchor = 0;
            m_caret = m_text.size();
        }

        /// Selects the run of same kind characters that contains the character at index
        void select_word_at(size_t index) noexcept
        {
            if (m_text.empty()) {
                return;
            }

            index = std::min(index, m_text.size() - 1);
            const auto kind = classify(m_text[index]);

            size_t begin = index;
            while (begin > 0 && classify(m_text[begin - 1]) == kind) {
                --begin;
            }

            size_t end = index + 1;
            while (end < m_text.size() && classify(m_text[end]) == kind) {
                ++end;
            }

            m_anchor = begin;
            m_caret = end;
        }

        /// Typed character. Control characters are ignored. @return true if the text has changed
        bool insert_char(char32_t c)
        {
            if (!is_printable(c)) {
                return false;
            }
            return replace_selection(std::u32string(1, c));
        }

        /// Pasted text. Line breaks and tabs become spaces. @return true if the text has changed
        bool insert(std::string_view utf8)
        {
            std::u32string chars;
            for (char32_t c : decode(utf8)) {
                if (c == U'\n' || c == U'\t') {
                    c = U' ';
                }
                if (is_printable(c)) {
                    chars.push_back(c);
                }
            }
            return replace_selection(std::move(chars));
        }

        /// Backspace. @return true if the text has changed
        bool erase_backward(bool word)
        {
            if (!has_selection()) {
                if (m_caret == 0) {
                    return false;
                }
                m_anchor = word ? prev_word(m_caret) : m_caret - 1;
            }
            erase_selection();
            return true;
        }

        /// Delete. @return true if the text has changed
        bool erase_forward(bool word)
        {
            if (!has_selection()) {
                if (m_caret == m_text.size()) {
                    return false;
                }
                m_anchor = word ? next_word(m_caret) : m_caret + 1;
            }
            erase_selection();
            return true;
        }

    private:
        enum class char_kind
        {
            space,
            punctuation,
            word,
        };

        static char_kind classify(char32_t c) noexcept
        {
            if (c == U' ' || c == 0x00A0) {
                return char_kind::space;
            }
            const bool ascii_punct = c < 128 && !((c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= U'0' && c <= U'9') || c == U'_');
            return ascii_punct ? char_kind::punctuation : char_kind::word;
        }

        static bool is_printable(char32_t c) noexcept
        {
            const bool control = c < 32 || (c >= 127 && c < 160);
            const bool surrogate = c >= 0xD800 && c <= 0xDFFF;
            return !control && !surrogate && c <= 0x10FFFF;
        }

        size_t prev_word(size_t pos) const noexcept
        {
            while (pos > 0 && classify(m_text[pos - 1]) == char_kind::space) {
                --pos;
            }
            if (pos > 0) {
                const auto kind = classify(m_text[pos - 1]);
                while (pos > 0 && classify(m_text[pos - 1]) == kind) {
                    --pos;
                }
            }
            return pos;
        }

        size_t next_word(size_t pos) const noexcept
        {
            if (pos < m_text.size()) {
                const auto kind = classify(m_text[pos]);
                while (pos < m_text.size() && classify(m_text[pos]) == kind) {
                    ++pos;
                }
            }
            while (pos < m_text.size() && classify(m_text[pos]) == char_kind::space) {
                ++pos;
            }
            return pos;
        }

        bool replace_selection(std::u32string chars)
        {
            if (m_max_length > 0) {
                const size_t kept = m_text.size() - (selection_end() - selection_begin());
                const size_t room = m_max_length > kept ? m_max_length - kept : 0;
                if (chars.size() > room) {
                    chars.resize(room);
                }
            }

            if (chars.empty()) {
                return false;
            }

            erase_selection();
            m_text.insert(m_caret, chars);
            m_caret += chars.size();
            m_anchor = m_caret;
            return true;
        }

        void erase_selection()
        {
            const size_t begin = selection_begin();
            m_text.erase(begin, selection_end() - begin);
            m_caret = m_anchor = begin;
        }

        static std::u32string decode(std::string_view s)
        {
            std::u32string out;
            size_t         i = 0;

            while (i < s.size()) {
                const auto lead = static_cast<unsigned char>(s[i]);
                const int  extra = lead < 0x80 ? 0 : (lead >> 5) == 0x6 ? 1
                                               : (lead >> 4) == 0xE     ? 2
                                               : (lead >> 3) == 0x1E    ? 3
                                                                        : -1;

                if (extra < 0 || i + extra >= s.size()) {
                    out.push_back(0xFFFD);
                    ++i;
                    continue;
                }

                char32_t c = extra == 0 ? lead : lead & (0x3F >> extra);
                bool     valid = true;

                for (int k = 1; k <= extra; ++k) {
                    const auto next = static_cast<unsigned char>(s[i + k]);
                    if ((next & 0xC0) != 0x80) {
                        valid = false;
                        break;
                    }
                    c = (c << 6) | (next & 0x3F);
                }

                out.push_back(valid ? c : 0xFFFD);
                i += valid ? extra + 1 : 1;
            }

            return out;
        }

        static std::string encode(std::u32string_view s)
        {
            std::string out;

            for (const char32_t c : s) {
                if (c < 0x80) {
                    out.push_back(static_cast<char>(c));
                } else if (c < 0x800) {
                    out.push_back(static_cast<char>(0xC0 | (c >> 6)));
                    out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
                } else if (c < 0x10000) {
                    out.push_back(static_cast<char>(0xE0 | (c >> 12)));
                    out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
                } else {
                    out.push_back(static_cast<char>(0xF0 | (c >> 18)));
                    out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
                }
            }

            return out;
        }

    private:
        std::u32string m_text;
        size_t         m_caret = 0;
        size_t         m_anchor = 0; // the other end of the selection
        size_t         m_max_length = 0;
    };

} // namespace tavros::ui
