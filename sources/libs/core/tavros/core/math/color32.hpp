#pragma once

#include <tavros/core/types.hpp>
#include <tavros/core/math/vec4.hpp>
#include <tavros/core/string_view.hpp>

namespace tavros::math
{

    /**
     * @brief 8-bit per channel RGBA color packed into 32 bits.
     *
     * Provides simple utilities for manipulating 8-bit color values, converting
     * from floating-point colors, linear interpolation, and checking transparency.
     */
    class color32
    {
    public:
        /**
         * @brief Default-initializes the color to 0x00000000.
         */
        constexpr color32() noexcept
            : packed(0)
        {
        }

        /**
         * @brief Initializes the color from individual 8-bit channels.
         *
         * @param r Red channel.
         * @param g Green channel.
         * @param b Blue channel.
         * @param a Alpha channel (defaults to 255).
         */
        constexpr color32(uint8 r, uint8 g, uint8 b, uint8 a = 255) noexcept
            : r(r)
            , g(g)
            , b(b)
            , a(a)
        {
        }

        /**
         * @brief Initializes the color from uint32 color.
         *
         * @param rgba Red Green Blue and Alpha channels or 0xAABBGGRR.
         */
        constexpr color32(uint32 rgba) noexcept
            : packed(rgba)
        {
        }

        /**
         * @brief Converts a floating-point vec4 color to 8-bit RGBA.
         *
         * @param color Input color where each component is in [0.0, 1.0].
         */
        constexpr color32(const vec4& color) noexcept
            : r(static_cast<uint8>(color.r * 255.0f))
            , g(static_cast<uint8>(color.g * 255.0f))
            , b(static_cast<uint8>(color.b * 255.0f))
            , a(static_cast<uint8>(color.a * 255.0f))
        {
        }

        constexpr bool operator==(const color32& other) const noexcept
        {
            return packed == other.packed;
        }

        constexpr bool operator!=(const color32& other) const noexcept
        {
            return packed != other.packed;
        }

        /**
         * @brief Sets the color from 8-bit channels (packed into uint32).
         */
        constexpr void set(uint8 r, uint8 g, uint8 b, uint8 a) noexcept
        {
            packed = (static_cast<uint32>(r) << 24) | (static_cast<uint32>(g) << 16) | (static_cast<uint32>(b) << 8) | (static_cast<uint32>(a) << 0);
        }

        /**
         * @brief Sets the color from vec4.
         */
        constexpr void set(const vec4& color) noexcept
        {
            r = static_cast<uint8>(color.r * 255.0f);
            g = static_cast<uint8>(color.g * 255.0f);
            b = static_cast<uint8>(color.b * 255.0f);
            a = static_cast<uint8>(color.a * 255.0f);
        }

        /**
         * @brief Returns true if alpha == 0.
         */
        constexpr bool is_transparent() const noexcept
        {
            return a == 0;
        }

        /**
         * @brief Returns true if alpha == 255.
         */
        constexpr bool is_opaque() const noexcept
        {
            return a == 255;
        }

        /**
         * @brief Linearly interpolates between two colors.
         *
         * @param c1 First color.
         * @param c2 Second color.
         * @param t Interpolation factor in [0, 1].
         */
        static constexpr color32 lerp(const color32& c1, const color32& c2, float t)
        {
            const int32 ti = static_cast<int32>(t * 256.0f);
            return color32(
                static_cast<uint8>(static_cast<int32>(c1.r) + ((static_cast<int32>(c2.r) - static_cast<int32>(c1.r)) * static_cast<int32>(ti) >> 8)),
                static_cast<uint8>(static_cast<int32>(c1.g) + ((static_cast<int32>(c2.g) - static_cast<int32>(c1.g)) * static_cast<int32>(ti) >> 8)),
                static_cast<uint8>(static_cast<int32>(c1.b) + ((static_cast<int32>(c2.b) - static_cast<int32>(c1.b)) * static_cast<int32>(ti) >> 8)),
                static_cast<uint8>(static_cast<int32>(c1.a) + ((static_cast<int32>(c2.a) - static_cast<int32>(c1.a)) * static_cast<int32>(ti) >> 8))
            );
        }

    public:
        union
        {
            struct
            {
                uint8 r, g, b, a;
            };
            uint32 packed; /// Packed RGBA value in 0xAABBGGRR format.
        };
    };

    static_assert(sizeof(color32) == 4);


    namespace colors
    {
        // Basic colors (CSS)
        inline constexpr color32 k_black{0xFF000000};
        inline constexpr color32 k_silver{0xFFC0C0C0};
        inline constexpr color32 k_gray{0xFF808080};
        inline constexpr color32 k_white{0xFFFFFFFF};
        inline constexpr color32 k_maroon{0xFF000080};
        inline constexpr color32 k_red{0xFF0000FF};
        inline constexpr color32 k_purple{0xFF800080};
        inline constexpr color32 k_fuchsia{0xFFFF00FF};
        inline constexpr color32 k_green{0xFF008000};
        inline constexpr color32 k_lime{0xFF00FF00};
        inline constexpr color32 k_olive{0xFF008080};
        inline constexpr color32 k_yellow{0xFF00FFFF};
        inline constexpr color32 k_navy{0xFF800000};
        inline constexpr color32 k_blue{0xFFFF0000};
        inline constexpr color32 k_teal{0xFF808000};
        inline constexpr color32 k_aqua{0xFFFFFF00};
        inline constexpr color32 k_transparent{0x00FFFFFF};

        // Neutral colors
        inline constexpr color32 k_off_white{0xFFF5F5F5};
        inline constexpr color32 k_gainsboro{0xFFDCDCDC};
        inline constexpr color32 k_dark_gray{0xFF404040};
        inline constexpr color32 k_dim_gray{0xFF696969};
        inline constexpr color32 k_dark_charcoal{0xFF2F2F2F};
        inline constexpr color32 k_nero{0xFF1C1C1C};
        inline constexpr color32 k_beige{0xFFF5F5DC};

        // Accent colors
        inline constexpr color32 k_azure{0xFFF6823B};
        inline constexpr color32 k_indigo{0xFFF16663};
        inline constexpr color32 k_amethyst{0xFFF65C8B};
        inline constexpr color32 k_cyan{0xFFD4B606};
        inline constexpr color32 k_turquoise{0xFFA6B814};
        inline constexpr color32 k_pink{0xFF9948EC};

        // Additional accent colors
        inline constexpr color32 k_cerulean{0xFFE9A50E};
        inline constexpr color32 k_chartreuse{0xFF16CC84};
        inline constexpr color32 k_tangerine{0xFF1687F9};
        inline constexpr color32 k_mauve{0xFFF979E8};
        inline constexpr color32 k_phlox{0xFFF044D9};
        inline constexpr color32 k_vermilion{0xFF3442E3};
    } // namespace colors

    /**
     * format: #RRGGBBAA
     * format: #RRGGBB (AA == FF)
     * format: #RGB (A == FF)
     * format: #RGBA
     */
    constexpr color32 make_color32(core::string_view hex) noexcept
    {
        constexpr auto k_invalid_color = color32(0xFF000080);

        const auto* p = hex.data();
        const auto* end = p + hex.size();

        // Optional hash
        if (p < end) {
            if (*p == '#') {
                ++p;
            }
        }

        // Parse up to 8 hex digits, stop at the first invalid character
        uint32 d[8] = {};
        uint32 n = 0;

        while (p < end && n < 8) {
            const char c = *p;
            uint32     v = 0;

            if (c >= '0' && c <= '9') {
                v = static_cast<uint32>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                v = static_cast<uint32>(c - 'a') + 10;
            } else if (c >= 'A' && c <= 'F') {
                v = static_cast<uint32>(c - 'A') + 10;
            } else {
                break;
            }

            d[n++] = v;
            ++p;
        }

        switch (n) {
        case 8: // RRGGBBAA
            return color32(
                static_cast<uint8>((d[0] << 4) | d[1]),
                static_cast<uint8>((d[2] << 4) | d[3]),
                static_cast<uint8>((d[4] << 4) | d[5]),
                static_cast<uint8>((d[6] << 4) | d[7])
            );
        case 6: // RRGGBB
            return color32(
                static_cast<uint8>((d[0] << 4) | d[1]),
                static_cast<uint8>((d[2] << 4) | d[3]),
                static_cast<uint8>((d[4] << 4) | d[5])
            );
        case 4: // RGBA
            return color32(
                static_cast<uint8>(d[0] * 17),
                static_cast<uint8>(d[1] * 17),
                static_cast<uint8>(d[2] * 17),
                static_cast<uint8>(d[3] * 17)
            );
        case 3: // RGB
            return color32(
                static_cast<uint8>(d[0] * 17),
                static_cast<uint8>(d[1] * 17),
                static_cast<uint8>(d[2] * 17)
            );
        default:
            return k_invalid_color;
        }
    }

} // namespace tavros::math
