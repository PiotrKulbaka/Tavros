#pragma once

#include <tavros/core/types.hpp>
#include <tavros/core/containers/vector.hpp>
#include <tavros/core/string.hpp>
#include <tavros/core/string_view.hpp>
#include <tavros/core/memory/buffer_view.hpp>

namespace tavros::core
{

    /**
     * @brief Extracts a single Unicode code point from a UTF-8 encoded byte sequence.
     *
     * Decodes the next UTF-8 sequence starting at `text` and returns the corresponding
     * Unicode code point as a `char32`. Advances the output pointer `*out` to the
     * position immediately after the decoded sequence.
     *
     * The function performs strict validation of UTF-8 byte patterns:
     * - Invalid or truncated sequences return the replacement character (`U+FFFD`).
     * - Overlong encodings and invalid code points (e.g., surrogate halves) are rejected.
     * - If `text == end`, the function returns `0` and sets `*out = end`.
     *
     * @param text Pointer to the start of the UTF-8 sequence.
     * @param end  Pointer to one past the last valid byte in the buffer.
     * @param out  Output pointer that receives the position after the parsed sequence.
     * @return The decoded Unicode code point, or 0xFFFD (replacement character) on error.
     */
    char32 extract_utf8_codepoint(const char* text, const char* end, const char** out) noexcept;

    /**
     * @brief Writes a code point as a UTF-8 sequence.
     *
     * Surrogates and values above 0x10FFFF are written as U+FFFD.
     *
     * @param out Buffer with room for at least 4 bytes.
     * @return Position after the written bytes.
     */
    char* encode_utf8_codepoint(char32 cp, char* out) noexcept;

    /**
     * @brief Extracts a single Unicode code point from a UTF-16 sequence.
     *
     * The code units must be in the byte order of the processor. Works like
     * extract_utf8_codepoint(): an unpaired surrogate returns the replacement
     * character (`U+FFFD`), and if `text == end`, returns `0`.
     *
     * @param text Pointer to the start of the sequence.
     * @param end  Pointer to one past the last code unit.
     * @param out  Output pointer that receives the position after the parsed sequence.
     */
    char32 extract_utf16_codepoint(const char16* text, const char16* end, const char16** out) noexcept;

    /**
     * @brief Writes a code point as a UTF-16 sequence.
     *
     * Code units are written in the byte order of the processor. Surrogates and
     * values above 0x10FFFF are written as U+FFFD.
     *
     * @param out Buffer with room for at least 2 code units.
     * @return Position after the written code units.
     */
    char16* encode_utf16_codepoint(char32 cp, char16* out) noexcept;

    /**
     * @brief Check whether a codepoint is a Unicode line break character.
     *
     * Recognizes:
     *  - U+000A LINE FEED
     *  - U+2028 LINE SEPARATOR
     *  - U+2029 PARAGRAPH SEPARATOR
     *
     * @param cp Unicode codepoint.
     * @return True if the codepoint represents a line break.
     */
    bool is_unicode_line_break(char32 cp) noexcept;

    /**
     * @brief Check whether a codepoint has the Unicode White_Space property.
     *
     * Includes ASCII whitespace characters and all Unicode space separators
     * defined by the Unicode White_Space property.
     *
     * @param cp Unicode codepoint.
     * @return True if the codepoint is considered whitespace.
     */
    bool is_unicode_whitespace(char32 cp) noexcept;

    /**
     * @brief Checks whether a Unicode code point is valid.
     *
     * A valid code point is within the Unicode range U+0000 to U+10FFFF
     * and is not a surrogate code point (U+D800 to U+DFFF).
     *
     * @param c Unicode code point.
     * @return True if the code point is valid.
     */
    bool is_unicode_valid(char32 c) noexcept;

    /**
     * @brief Checks whether a Unicode code point is a control character.
     *
     * Recognizes the C0 and C1 control character ranges:
     * - U+0000 to U+001F
     * - U+007F to U+009F
     *
     * @param c Unicode code point.
     * @return True if the code point is a control character.
     */
    bool is_unicode_control(char32 c) noexcept;

    /**
     * @brief Appends UTF-8 text decoded as UTF-32 to an existing vector.
     *
     * Decodes the input using extract_utf8_codepoint() and appends
     * the resulting code points to @p out. Invalid UTF-8 sequences
     * are replaced with U+FFFD.
     *
     * Existing contents of @p out are preserved.
     *
     * @param str UTF-8 encoded input string.
     * @param out Vector receiving the decoded Unicode code points.
     */
    void append_utf8_to_utf32(string_view str, vector<char32>& out);

    /**
     * @brief Appends UTF-32 code points encoded as UTF-8 to an existing string.
     *
     * Encodes each code point using encode_utf8_codepoint() and appends
     * the resulting UTF-8 bytes to @p out. Invalid code points are
     * replaced with U+FFFD.
     *
     * Existing contents of @p out are preserved.
     *
     * @param chars UTF-32 code points to encode.
     * @param out String receiving the encoded UTF-8 bytes.
     */
    void append_utf32_to_utf8(buffer_view<char32> chars, string& out);

    /**
     * @brief Checks whether a byte is a UTF-8 continuation byte.
     *
     * A continuation byte has the bit pattern `10xxxxxx`. It never starts a
     * code point: it only continues a multi-byte sequence.
     *
     * @param c Byte to check.
     * @return True if the byte is a continuation byte.
     */
    bool is_utf8_continuation(char c) noexcept;

    /**
     * @brief Converts a byte offset in a UTF-8 string to a code point index.
     *
     * Counts the code points that start before @p byte_offset.
     *
     * - If @p byte_offset points into the middle of a sequence, it is rounded
     *   down to the start of that code point.
     * - If @p byte_offset is greater than `s.size()`, it is clamped to `s.size()`.
     *
     * The string is expected to be valid UTF-8. Complexity is O(byte_offset).
     *
     * @param s           UTF-8 encoded string.
     * @param byte_offset Offset in bytes from the start of @p s.
     * @return Index of the code point that contains @p byte_offset
     *         (the code point count when the offset is at or past the end).
     */
    size_t utf8_byte_offset_to_codepoint_index(string_view s, size_t byte_offset) noexcept;

    /**
     * @brief Converts a code point index in a UTF-8 string to a byte offset.
     *
     * The returned offset always lies on a code point boundary.
     * If @p codepoint_index is greater than or equal to the number of code points,
     * the result is `s.size()`.
     *
     * The string is expected to be valid UTF-8. Complexity is O(codepoint_index).
     *
     * @param s               UTF-8 encoded string.
     * @param codepoint_index Index of the code point.
     * @return Byte offset of the start of the code point, or `s.size()` if out of range.
     */
    size_t utf8_codepoint_index_to_byte_offset(string_view s, size_t codepoint_index) noexcept;

} // namespace tavros::core
