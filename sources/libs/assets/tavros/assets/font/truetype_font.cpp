#include <tavros/assets/font/truetype_font.hpp>

#include <tavros/core/logger/logger.hpp>
#include <tavros/core/defines.hpp>
#include <tavros/core/math/functions/clamp.hpp>
#include <tavros/core/exception.hpp>
#include <tavros/core/memory/memory.hpp>
#include <tavros/core/endian.hpp>
#include <tavros/core/utf.hpp>

#include <stb/stb_truetype.h>

namespace
{
    tavros::core::logger logger("truetype_font");

    // Identifiers of the 'name' table strings (OpenType specification)
    constexpr int32 k_name_copyright = 0;
    constexpr int32 k_name_family = 1;     // "Roboto"
    constexpr int32 k_name_subfamily = 2;  // "Bold"
    constexpr int32 k_name_unique_id = 3;
    constexpr int32 k_name_full = 4;       // "Roboto Bold"
    constexpr int32 k_name_version = 5;    // "Version 2.137"
    constexpr int32 k_name_postscript = 6; // "Roboto-Bold"
    constexpr int32 k_name_trademark = 7;
    constexpr int32 k_name_manufacturer = 8;
    constexpr int32 k_name_designer = 9;
    constexpr int32 k_name_description = 10;
    constexpr int32 k_name_vendor_url = 11;
    constexpr int32 k_name_designer_url = 12;
    constexpr int32 k_name_license = 13;
    constexpr int32 k_name_license_url = 14;
    // 15 is reserved
    constexpr int32 k_name_typographic_family = 16;    // preferred over family
    constexpr int32 k_name_typographic_subfamily = 17; // preferred over subfamily
    constexpr int32 k_name_compatible_full = 18;       // Macintosh only
    constexpr int32 k_name_sample_text = 19;
    constexpr int32 k_name_postscript_cid = 20;
    constexpr int32 k_name_wws_family = 21;        // weight, width, slope model
    constexpr int32 k_name_wws_subfamily = 22;
    constexpr int32 k_name_light_palette = 23;     // color fonts
    constexpr int32 k_name_dark_palette = 24;      // color fonts
    constexpr int32 k_name_variations_prefix = 25; // variable fonts

    constexpr uint32 k_max_codepoint = 0x10FFFF;

    struct name_entry
    {
        int32       id;
        const char* label;
    };

    constexpr name_entry k_name_entries[] = {
        {k_name_copyright, "copyright"},
        {k_name_family, "family"},
        {k_name_subfamily, "subfamily"},
        {k_name_unique_id, "unique id"},
        {k_name_full, "full name"},
        {k_name_version, "version"},
        {k_name_postscript, "postscript name"},
        {k_name_trademark, "trademark"},
        {k_name_manufacturer, "manufacturer"},
        {k_name_designer, "designer"},
        {k_name_description, "description"},
        {k_name_vendor_url, "vendor url"},
        {k_name_designer_url, "designer url"},
        {k_name_license, "license"},
        {k_name_license_url, "license url"},
        {k_name_typographic_family, "typographic family"},
        {k_name_typographic_subfamily, "typographic subfamily"},
        {k_name_compatible_full, "compatible full name"},
        {k_name_sample_text, "sample text"},
        {k_name_postscript_cid, "postscript cid name"},
        {k_name_wws_family, "wws family"},
        {k_name_wws_subfamily, "wws subfamily"},
        {k_name_light_palette, "light palette"},
        {k_name_dark_palette, "dark palette"},
        {k_name_variations_prefix, "variations prefix"},
    };

    struct cp_range
    {
        uint32 first = 0;
        uint32 last = 0; // inclusive
    };

    // TrueType data is big-endian
    uint32 read_u16(const uint8* p) noexcept
    {
        return (static_cast<uint32>(p[0]) << 8) | p[1];
    }

    uint32 read_u32(const uint8* p) noexcept
    {
        return (read_u16(p) << 16) | read_u16(p + 2);
    }

    /**
     * Reads the codepoint ranges listed in the 'cmap' subtable selected by stbtt_InitFont.
     * A range can contain codepoints without a glyph, stbtt_FindGlyphIndex returns 0 for them.
     * Returns nothing if the subtable format is not supported by stb_truetype.
     */
    tavros::core::vector<cp_range> read_cmap_ranges(const stbtt_fontinfo& info)
    {
        const uint8* table = info.data + info.index_map;

        tavros::core::vector<cp_range> ranges;

        switch (read_u16(table)) { // format
        case 0: {                  // byte encoding table
            const uint32 length = read_u16(table + 2);
            if (length > 6) {
                ranges.push_back({0, std::min<uint32>(length - 6, 256) - 1});
            }
        } break;

        case 4: { // segments of the Basic Multilingual Plane
            const uint32 count = read_u16(table + 6) / 2;
            const uint8* ends = table + 14;
            const uint8* starts = ends + count * 2 + 2; // +2: reserved padding

            for (uint32 i = 0; i < count; ++i) {
                ranges.push_back({read_u16(starts + i * 2), read_u16(ends + i * 2)});
            }
        } break;

        case 6: { // single dense range
            const uint32 first = read_u16(table + 6);
            const uint32 count = read_u16(table + 8);
            if (count > 0) {
                ranges.push_back({first, first + count - 1});
            }
        } break;

        case 12: // groups covering the whole Unicode
        case 13: {
            const uint32 count = read_u32(table + 12);
            const uint8* group = table + 16;

            for (uint32 i = 0; i < count; ++i, group += 12) {
                ranges.push_back({read_u32(group), read_u32(group + 4)});
            }
        } break;

        default:
            break;
        }

        return ranges;
    }

    /// Sorts the ranges, drops invalid ones and merges overlapping and adjacent ones
    tavros::core::vector<cp_range> sort_and_merge(tavros::core::vector<cp_range> ranges)
    {
        std::sort(ranges.begin(), ranges.end(), [](const cp_range& lhs, const cp_range& rhs) noexcept {
            return lhs.first < rhs.first;
        });

        size_t dst = 0;

        for (size_t src = 0; src < ranges.size(); ++src) {
            auto range = ranges[src];
            range.last = std::min(range.last, k_max_codepoint);

            // Skip invalid ranges
            if (range.first > range.last) {
                continue;
            }

            if (dst != 0 && range.first <= ranges[dst - 1].last + 1) {
                ranges[dst - 1].last = std::max(ranges[dst - 1].last, range.last);
            } else {
                ranges[dst++] = range;
            }
        }

        ranges.resize(dst);

        return ranges;
    }


    tavros::core::string utf16_to_utf8(tavros::core::buffer_view<const char16> text)
    {
        tavros::core::string result;
        const char16*        it = text.data();
        const char16*        end = it + text.size();

        while (it < end) {
            char        buf[4];
            const auto  ch = tavros::core::extract_utf16_codepoint(it, end, &it);
            const char* last = tavros::core::encode_utf8_codepoint(ch, buf);
            result.append(buf, static_cast<size_t>(last - buf));
        }

        return result;
    }

    /// Decodes a UTF-16 big-endian string of the font file
    tavros::core::string decode_name(const char* str, int32 length)
    {
        if (length < 2) {
            return {};
        }

        // A copy: the font data must stay unchanged, and 'str' can be misaligned
        tavros::core::vector<char16> units(static_cast<size_t>(length) / 2);
        std::memcpy(units.data(), str, units.size() * sizeof(char16));

        auto buf = tavros::core::buffer_view<char16>(units);
        tavros::core::big_to_native(buf);
        return utf16_to_utf8(units);
    }

    /// Returns a string of the 'name' table in English, empty if there is none
    tavros::core::string read_name_string(const stbtt_fontinfo& info, int32 name_id)
    {
        struct source
        {
            int32 platform;
            int32 encoding;
            int32 language;
        };

        // All of them are UTF-16 big-endian
        constexpr source sources[] = {
            {STBTT_PLATFORM_ID_MICROSOFT, STBTT_MS_EID_UNICODE_BMP, STBTT_MS_LANG_ENGLISH},
            {STBTT_PLATFORM_ID_MICROSOFT, STBTT_MS_EID_UNICODE_FULL, STBTT_MS_LANG_ENGLISH},
            {STBTT_PLATFORM_ID_MICROSOFT, STBTT_MS_EID_SYMBOL, STBTT_MS_LANG_ENGLISH},
            {STBTT_PLATFORM_ID_UNICODE, STBTT_UNICODE_EID_UNICODE_2_0_BMP, 0},
        };

        int length = 0;

        for (const auto& s : sources) {
            if (const char* str = stbtt_GetFontNameString(&info, &length, s.platform, s.encoding, s.language, name_id)) {
                return decode_name(reinterpret_cast<const char*>(str), static_cast<size_t>(length));
            }
        }

        // Old Macintosh record, one byte per character. Only ASCII is kept
        tavros::core::string out;
        if (const char* str = stbtt_GetFontNameString(&info, &length, STBTT_PLATFORM_ID_MAC, 0, 0, name_id)) {
            for (int i = 0; i < length; ++i) {
                out += static_cast<unsigned char>(str[i]) < 0x80 ? str[i] : '?';
            }
        }

        return out;
    }

    /// Typographic name if the font has it, otherwise the basic one
    tavros::core::string read_name(const stbtt_fontinfo& info, int32 typographic_id, int32 basic_id)
    {
        auto name = read_name_string(info, typographic_id);
        return name.empty() ? read_name_string(info, basic_id) : name;
    }

    void log_font_names(const stbtt_fontinfo& info)
    {
        for (const auto& [id, label] : k_name_entries) {
            const auto value = read_name_string(info, id);
            if (!value.empty()) {
                logger.debug("  {}: {}", label, value);
            }
        }
    }
} // namespace

namespace tavros::assets
{

    struct truetype_font::impl
    {
        stbtt_fontinfo info;
    };

    truetype_font::truetype_font(core::dynamic_buffer<uint8> font_data)
        : font()
        , m_font_data(std::move(font_data))
        , m_scale(0.0f)
    {
        m_impl = core::make_unique<impl>();

        if (stbtt_InitFont(&m_impl->info, m_font_data.data(), 0) == 0) {
            throw core::format_error(core::format_error_tag::invalid_data, "Failed to init font data");
        }

        int32 ascent, descent, line_gap;
        stbtt_GetFontVMetrics(&m_impl->info, &ascent, &descent, &line_gap);
        m_scale = stbtt_ScaleForMappingEmToPixels(&m_impl->info, 1.0f);

        m_font_metrics.ascent_y = static_cast<float>(ascent) * m_scale;
        m_font_metrics.descent_y = static_cast<float>(descent) * m_scale;
        m_font_metrics.line_gap_y = static_cast<float>(line_gap) * m_scale;

        log_font_names(m_impl->info);

        // Ascending order without duplicates
        const auto ranges = sort_and_merge(read_cmap_ranges(m_impl->info));
        if (ranges.empty()) {
            throw core::format_error(core::format_error_tag::invalid_data, "Unsupported or empty font character map");
        }

        for (const auto& range : ranges) {
            // A null codepoint has already been added above so skip it
            for (uint32 cp = std::max<uint32>(range.first, 1); cp <= range.last; ++cp) {
                int32 glyph_idx = stbtt_FindGlyphIndex(&m_impl->info, static_cast<int32>(cp));
                if (glyph_idx == 0) {
                    continue;
                }

                int32 advance_width = 0, left_side_bearing = 0;
                stbtt_GetGlyphHMetrics(&m_impl->info, glyph_idx, &advance_width, &left_side_bearing);

                math::vec2  advance(static_cast<float>(advance_width) * m_scale, 0.0f);
                math::vec2  bearing(static_cast<float>(left_side_bearing) * m_scale, 0.0f);
                math::size2 size;

                int32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
                if (stbtt_GetGlyphBox(&m_impl->info, glyph_idx, &x0, &y0, &x1, &y1)) {
                    auto x0f = static_cast<float>(x0) * m_scale;
                    auto y0f = static_cast<float>(-y1) * m_scale;
                    auto x1f = static_cast<float>(x1) * m_scale;
                    auto y1f = static_cast<float>(-y0) * m_scale;

                    bearing.y = y1f;
                    size = math::size2(x1f - x0f, y1f - y0f);

                    m_font_metrics.max_glyph_width = std::max(m_font_metrics.max_glyph_width, size.width);
                }

                m_glyphs.emplace_back(static_cast<char32>(cp), glyph_metrics{advance, bearing, size});
            }
        }
    }

    truetype_font::~truetype_font() noexcept
    {
        m_impl = nullptr;
    }

    math::isize2 truetype_font::glyph_bitmap_size_internal(glyph_index idx, float glyph_scale_pix, float glyph_sdf_pad_pix) const noexcept
    {
        const auto& g = get_glyph_info(idx);
        const int32 stbtt_glyph_idx = stbtt_FindGlyphIndex(&m_impl->info, g.codepoint);
        const float scale = m_scale * glyph_scale_pix;

        int32 ix0 = 0, iy0 = 0, ix1 = 0, iy1 = 0;
        stbtt_GetGlyphBitmapBox(&m_impl->info, stbtt_glyph_idx, scale, scale, &ix0, &iy0, &ix1, &iy1);

        // Empty glyphs
        if (ix0 == ix1 || iy0 == iy1) {
            return math::ivec2(0, 0);
        }

        const int32 pad2 = static_cast<int32>(math::ceil(glyph_sdf_pad_pix)) * 2;

        return math::ivec2((ix1 - ix0) + pad2, (iy1 - iy0) + pad2);
    }

    void truetype_font::bake_glyph_bitmap_internal(glyph_index idx, float glyph_scale_pix, float glyph_sdf_pad_pix, core::buffer_view<uint8> pixels, uint32 pixels_stride) const noexcept
    {
        const auto& g = get_glyph_info(idx);

        auto pad = static_cast<int32>(math::ceil(glyph_sdf_pad_pix));
        auto pix_dist_scale = pad == 0 ? 256.0f : 128.0f / static_cast<float>(pad);

        int32 stbtt_glyph_idx = stbtt_FindGlyphIndex(&m_impl->info, g.codepoint);
        stbtt_MakeGlyphSDF(&m_impl->info, m_scale * glyph_scale_pix, stbtt_glyph_idx, pad, 128, pix_dist_scale, pixels.data(), pixels_stride, nullptr, nullptr, nullptr, nullptr);
    }

    float truetype_font::get_kerning_internal(char32 cp1, char32 cp2) const noexcept
    {
        return stbtt_GetCodepointKernAdvance(&m_impl->info, cp1, cp2) * m_scale;
    }

} // namespace tavros::assets
