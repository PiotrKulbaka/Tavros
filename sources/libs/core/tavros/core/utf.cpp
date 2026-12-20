#include <tavros/core/utf.hpp>

#include <tavros/core/debug/assert.hpp>

namespace tavros::core
{
    namespace
    {
        constexpr char32 k_replacement = 0xFFFD;
    }

    char32 extract_utf8_codepoint(const char* text, const char* end, const char** out) noexcept
    {
        TAV_ASSERT(text);
        TAV_ASSERT(end);
        TAV_ASSERT(out);
        TAV_ASSERT(text <= end);

        if (text + 0 == end) {
            *out = end;
            return 0;
        }

        char32 c0 = static_cast<uint8>(text[0]);
        if (!(c0 & 0x80)) {
            *out = text + 1;
            return c0;
        }

        if (text + 1 == end) {
            *out = end;
            return k_replacement;
        }

        char32 c1 = static_cast<uint8>(text[1]);
        if ((c1 & 0xC0) != 0x80) {
            *out = text + 1;
            return k_replacement;
        }

        if ((c0 & 0xE0) == 0xC0) {
            char32 cp = ((c0 & 0x1F) << 6) | (c1 & 0x3F);
            *out = text + 2;
            return cp < 0x80 ? k_replacement : cp;
        }

        if (text + 2 == end) {
            *out = end;
            return k_replacement;
        }

        char32 c2 = static_cast<uint8>(text[2]);
        if ((c2 & 0xC0) != 0x80) {
            *out = text + 1;
            return k_replacement;
        }

        if ((c0 & 0xF0) == 0xE0) {
            char32 cp = ((c0 & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
            *out = text + 3;
            return cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF) ? k_replacement : cp;
        }

        if (text + 3 == end) {
            *out = end;
            return k_replacement;
        }

        char32 c3 = static_cast<uint8>(text[3]);
        if ((c3 & 0xC0) != 0x80) {
            *out = text + 1;
            return k_replacement;
        }

        if ((c0 & 0xF8) == 0xF0) {
            char32 cp = ((c0 & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
            *out = text + 4;
            return cp < 0x10000 || cp > 0x10FFFF ? k_replacement : cp;
        }

        *out = text + 1;
        return k_replacement;
    }

    char* encode_utf8_codepoint(char32 cp, char* out) noexcept
    {
        TAV_ASSERT(out);

        if ((cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) {
            cp = k_replacement;
        }

        if (cp < 0x80) {
            *out++ = static_cast<char>(cp);
        } else if (cp < 0x800) {
            *out++ = static_cast<char>(0xC0 | (cp >> 6));
            *out++ = static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            *out++ = static_cast<char>(0xE0 | (cp >> 12));
            *out++ = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            *out++ = static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            *out++ = static_cast<char>(0xF0 | (cp >> 18));
            *out++ = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            *out++ = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            *out++ = static_cast<char>(0x80 | (cp & 0x3F));
        }

        return out;
    }

    char32 extract_utf16_codepoint(const char16* text, const char16* end, const char16** out) noexcept
    {
        TAV_ASSERT(text);
        TAV_ASSERT(end);
        TAV_ASSERT(out);
        TAV_ASSERT(text <= end);

        if (text == end) {
            *out = end;
            return 0;
        }

        const char32 w0 = text[0];
        *out = text + 1;

        if (w0 < 0xD800 || w0 > 0xDFFF) {
            return w0;
        }

        // A surrogate pair: the high half and then the low one
        if (w0 > 0xDBFF || text + 1 == end) {
            return k_replacement;
        }

        const char32 w1 = text[1];
        if (w1 < 0xDC00 || w1 > 0xDFFF) {
            return k_replacement;
        }

        *out = text + 2;
        return static_cast<char32>(0x10000 + ((w0 - 0xD800) << 10) + (w1 - 0xDC00));
    }

    char16* encode_utf16_codepoint(char32 cp, char16* out) noexcept
    {
        TAV_ASSERT(out);

        if ((cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) {
            cp = k_replacement;
        }

        if (cp < 0x10000) {
            *out++ = static_cast<char16>(cp);
        } else {
            cp -= 0x10000;
            *out++ = static_cast<char16>(0xD800 | (cp >> 10));   // high surrogate
            *out++ = static_cast<char16>(0xDC00 | (cp & 0x3FF)); // low surrogate
        }

        return out;
    }

    bool is_unicode_line_break(char32 cp) noexcept
    {
        return cp == U'\n' || cp == 0x2028 || cp == 0x2029;
    }

    bool is_unicode_whitespace(char32 cp) noexcept
    {
        switch (cp) {
        case U'\t':
            return true;
        case U'\n':
            return true;
        case U'\v':
            return true;
        case U'\f':
            return true;
        case U'\r':
            return true;
        case U' ':
            return true;
        case 0x0085:
            return true;
        case 0x00A0:
            return true;
        case 0x1680:
            return true;
        case 0x2000:
            return true;
        case 0x2001:
            return true;
        case 0x2002:
            return true;
        case 0x2003:
            return true;
        case 0x2004:
            return true;
        case 0x2005:
            return true;
        case 0x2006:
            return true;
        case 0x2007:
            return true;
        case 0x2008:
            return true;
        case 0x2009:
            return true;
        case 0x200A:
            return true;
        case 0x2028:
            return true;
        case 0x2029:
            return true;
        case 0x202F:
            return true;
        case 0x205F:
            return true;
        case 0x3000:
            return true;
        default:
            return false;
        }
    }

    bool is_unicode_valid(char32 c) noexcept
    {
        return c <= 0x10FFFF && !(c >= 0xD800 && c <= 0xDFFF);
    }

    bool is_unicode_control(char32 c) noexcept
    {
        return c < 32 || (c >= 127 && c < 160);
    }

    void append_utf8_to_utf32(string_view str, vector<char32>& out)
    {
        out.reserve(out.size() + str.length());

        const char* it = str.data();
        const char* end = it + str.length();

        char32 cp = 0;
        while (0 != (cp = extract_utf8_codepoint(it, end, &it))) {
            out.push_back(cp);
        }
    }

    void append_utf32_to_utf8(buffer_view<char32> chars, string& out)
    {
        for (size_t i = 0; i < chars.size(); ++i) {
            char        buffer[4];
            const char* end = encode_utf8_codepoint(chars[i], buffer);

            for (const char* p = buffer; p < end; ++p) {
                out.push_back(*p);
            }
        }
    }

    bool is_utf8_continuation(char c) noexcept
    {
        return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
    }

    size_t utf8_byte_offset_to_codepoint_index(string_view s, size_t byte_offset) noexcept
    {
        if (byte_offset > s.size()) {
            byte_offset = s.size();
        }

        size_t index = 0;
        for (size_t i = 0; i < byte_offset; ++i) {
            if (!is_utf8_continuation(s[i])) {
                ++index;
            }
        }

        // byte_offset is inside a sequence: its lead byte was already counted.
        if (byte_offset < s.size() && is_utf8_continuation(s[byte_offset])) {
            --index;
        }

        return index;
    }

    size_t utf8_codepoint_index_to_byte_offset(string_view s, size_t codepoint_index) noexcept
    {
        size_t pos = 0;

        while (codepoint_index > 0 && pos < s.size()) {
            ++pos;
            while (pos < s.size() && is_utf8_continuation(s[pos])) {
                ++pos;
            }
            --codepoint_index;
        }

        return pos;
    }

} // namespace tavros::core
