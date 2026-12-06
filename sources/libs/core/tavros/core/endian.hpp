#pragma once

#include <tavros/core/types.hpp>
#include <tavros/core/memory/buffer_view.hpp>

#include <bit>

namespace tavros::core
{

    /// A type whose byte order can be converted
    template<class T>
    concept endian_value = std::same_as<T, uint16> || std::same_as<T, uint32> || std::same_as<T, uint64>
                        || std::same_as<T, int16> || std::same_as<T, int32> || std::same_as<T, int64>
                        || std::same_as<T, char16> || std::same_as<T, char32>;

    /**
     * @brief Converts a value read as is from big-endian data to the byte order of the processor.
     */
    template<endian_value T>
    [[nodiscard]] constexpr T big_to_native(T v) noexcept
    {
        if constexpr (std::endian::native == std::endian::little) {
            return std::byteswap(v);
        } else {
            return v;
        }
    }

    /**
     * @brief Converts a value to big-endian before it is written as is.
     */
    [[nodiscard]] constexpr uint16 native_to_big(uint16 v) noexcept
    {
        if constexpr (std::endian::native == std::endian::little) {
            return std::byteswap(v);
        } else {
            return v;
        }
    }

    /**
     * @brief Converts big-endian values to the byte order of the processor in place.
     */
    template<endian_value T>
    constexpr void big_to_native(buffer_view<T> data) noexcept
    {
        for (auto& v : data) {
            v = big_to_native(v);
        }
    }

    /**
     * @brief Converts values to big-endian in place.
     */
    template<endian_value T>
    constexpr void native_to_big(buffer_view<T> data) noexcept
    {
        for (auto& v : data) {
            v = native_to_big(v);
        }
    }

} // namespace tavros::core
