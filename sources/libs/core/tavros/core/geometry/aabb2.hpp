#pragma once

#include <tavros/core/math.hpp>
#include <tavros/core/geometry/thickness4.hpp>

#include <cmath>
#include <limits>

namespace tavros::geometry
{

    /**
     * @brief 2D axis-aligned bounding box.
     *
     * The box is invalid if min > max on any axis.
     */
    class aabb2
    {
    public:
        /// @brief Constructs an invalid AABB.
        constexpr aabb2() noexcept
            : min(std::numeric_limits<float>::max())
            , max(std::numeric_limits<float>::lowest())
        {
        }

        /// @brief Constructs from minimum and maximum corners.
        constexpr aabb2(const math::vec2& min, const math::vec2& max) noexcept
            : min(min)
            , max(max)
        {
        }

        /// @brief Constructs from four sides.
        constexpr aabb2(float left, float top, float right, float bottom) noexcept
            : min(left, top)
            , max(right, bottom)
        {
        }

        /// @brief Translates by offset.
        constexpr aabb2& operator+=(const math::vec2& offset) noexcept
        {
            min += offset;
            max += offset;
            return *this;
        }

        /// @brief Translates by -offset.
        constexpr aabb2& operator-=(const math::vec2& offset) noexcept
        {
            min -= offset;
            max -= offset;
            return *this;
        }

        /// @brief Returns a copy translated by offset.
        [[nodiscard]] constexpr aabb2 operator+(const math::vec2& offset) const noexcept
        {
            return {min + offset, max + offset};
        }

        /// @brief Returns a copy translated by -offset.
        [[nodiscard]] constexpr aabb2 operator-(const math::vec2& offset) const noexcept
        {
            return {min - offset, max - offset};
        }

        /// @brief Returns the center point.
        [[nodiscard]] constexpr math::vec2 center() const noexcept
        {
            return (min + max) * 0.5f;
        }

        /// @brief Returns width and height.
        [[nodiscard]] constexpr math::vec2 size() const noexcept
        {
            return max - min;
        }

        /// @brief Returns half of the size.
        [[nodiscard]] constexpr math::vec2 half_size() const noexcept
        {
            return size() * 0.5f;
        }

        /// @brief Returns the width.
        [[nodiscard]] constexpr float width() const noexcept
        {
            return max.x - min.x;
        }

        /// @brief Returns the height.
        [[nodiscard]] constexpr float height() const noexcept
        {
            return max.y - min.y;
        }

        [[nodiscard]] constexpr float min_side() const noexcept
        {
            return size().min();
        }

        [[nodiscard]] constexpr float max_side() const noexcept
        {
            return size().max();
        }

        /// @brief Returns the area, or zero if empty.
        [[nodiscard]] constexpr float area() const noexcept
        {
            return is_empty() ? 0.0f : width() * height();
        }

        /// @brief Returns the perimeter, or zero if empty.
        [[nodiscard]] constexpr float perimeter() const noexcept
        {
            return is_empty() ? 0.0f : 2.0f * (width() + height());
        }

        /// @brief Checks whether the point is inside or on the boundary.
        [[nodiscard]] constexpr bool contains_point(const math::vec2& point) const noexcept
        {
            return point.x >= min.x && point.y >= min.y
                && point.x <= max.x && point.y <= max.y;
        }

        /// @brief Checks whether the intersection has positive area.
        [[nodiscard]] constexpr bool intersects(const aabb2& other) const noexcept
        {
            return !is_empty() && !other.is_empty()
                && min.x < other.max.x && max.x > other.min.x
                && min.y < other.max.y && max.y > other.min.y;
        }

        /// @brief Returns the intersection, or an invalid AABB if there is no overlap.
        [[nodiscard]] constexpr aabb2 intersection(const aabb2& other) const noexcept
        {
            if (!intersects(other)) {
                return {};
            }

            return {math::max(min, other.min), math::min(max, other.max)};
        }

        /// @brief Returns a copy with sides snapped to the nearest multiple of step (> 0).
        [[nodiscard]] aabb2 snapped(float step) const noexcept
        {
            TAV_ASSERT(step > 0.0f);

            const float inv_step = 1.0f / step;
            return {
                std::floor(min.x * inv_step + 0.5f) * step,
                std::floor(min.y * inv_step + 0.5f) * step,
                std::floor(max.x * inv_step + 0.5f) * step,
                std::floor(max.y * inv_step + 0.5f) * step
            };
        }

        /// @brief Returns the closest point inside or on the AABB. The AABB must be valid.
        [[nodiscard]] constexpr math::vec2 closest_point(const math::vec2& point) const noexcept
        {
            return {math::clamp(point.x, min.x, max.x), math::clamp(point.y, min.y, max.y)};
        }

        /// @brief Checks whether other lies completely inside this AABB.
        [[nodiscard]] constexpr bool contains(const aabb2& other) const noexcept
        {
            return is_valid() && other.is_valid()
                && min.x <= other.min.x && min.y <= other.min.y
                && max.x >= other.max.x && max.y >= other.max.y;
        }

        /// @brief Checks whether there is no positive area.
        [[nodiscard]] constexpr bool is_empty() const noexcept
        {
            return !is_valid() || width() <= 0.0f || height() <= 0.0f;
        }

        /// @brief Checks whether min <= max on both axes.
        [[nodiscard]] constexpr bool is_valid() const noexcept
        {
            return min.x <= max.x && min.y <= max.y;
        }

        /// @brief Expands to include a point.
        constexpr void expand(const math::vec2& point) noexcept
        {
            merge({point, point});
        }

        /// @brief Expands to include another AABB.
        constexpr void expand(const aabb2& other) noexcept
        {
            merge(other);
        }

        /// @brief Moves each side outward by the insets.
        constexpr void expand(const thickness4& insets) noexcept
        {
            *this = expanded(insets);
        }

        /// @brief Returns a copy with each side moved outward by the insets.
        [[nodiscard]] constexpr aabb2 expanded(const thickness4& insets) const noexcept
        {
            return {min.x - insets.left, min.y - insets.top, max.x + insets.right, max.y + insets.bottom};
        }

        /// @brief Moves each side inward by the insets.
        constexpr void shrink(const thickness4& insets) noexcept
        {
            *this = shrinked(insets);
        }

        /// @brief Returns a copy with each side moved inward by the insets.
        [[nodiscard]] constexpr aabb2 shrinked(const thickness4& insets) const noexcept
        {
            return {min.x + insets.left, min.y + insets.top, max.x - insets.right, max.y - insets.bottom};
        }

        /// @brief Returns an AABB enclosing both, ignoring invalid ones.
        [[nodiscard]] constexpr aabb2 merged(const aabb2& other) const noexcept
        {
            if (!is_valid()) {
                return other;
            }

            if (!other.is_valid()) {
                return *this;
            }

            return {math::min(min, other.min), math::max(max, other.max)};
        }

        /// @brief Expands to include another AABB, ignoring invalid ones.
        constexpr void merge(const aabb2& other) noexcept
        {
            *this = merged(other);
        }

        /// @brief Resets to the invalid state.
        constexpr void reset() noexcept
        {
            *this = aabb2();
        }

        /// @brief Returns the squared distance to a point, or infinity if invalid.
        [[nodiscard]] constexpr float distance_squared(const math::vec2& point) const noexcept
        {
            if (!is_valid()) {
                return std::numeric_limits<float>::infinity();
            }

            const float dx = math::max(min.x - point.x, 0.0f, point.x - max.x);
            const float dy = math::max(min.y - point.y, 0.0f, point.y - max.y);

            return dx * dx + dy * dy;
        }

        /// @brief Returns the distance to a point, or infinity if invalid.
        [[nodiscard]] float distance(const math::vec2& point) const noexcept
        {
            return std::sqrt(distance_squared(point));
        }

        /// @brief Returns the top-left corner.
        [[nodiscard]] constexpr math::vec2 left_top() const noexcept
        {
            return min;
        }

        /// @brief Returns the top-right corner.
        [[nodiscard]] constexpr math::vec2 right_top() const noexcept
        {
            return {max.x, min.y};
        }

        /// @brief Returns the bottom-left corner.
        [[nodiscard]] constexpr math::vec2 left_bottom() const noexcept
        {
            return {min.x, max.y};
        }

        /// @brief Returns the bottom-right corner.
        [[nodiscard]] constexpr math::vec2 right_bottom() const noexcept
        {
            return max;
        }

    public:
        union
        {
            struct
            {
                float left;
                float top;
                float right;
                float bottom;
            };
            struct
            {
                math::vec2 min;
                math::vec2 max;
            };
        };
    };

    static_assert(sizeof(aabb2) == 16, "incorrect size");
    static_assert(alignof(aabb2) == 4, "incorrect alignment");

} // namespace tavros::geometry
