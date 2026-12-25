#pragma once

#include <tavros/core/math/vec3.hpp>

namespace tavros::math
{

    /**
     * @brief Four-dimensional vector of floats
     *
     * Provides basic arithmetic operations, dot product,
     * linear interpolation, and direct access to components
     * Can be used for positions, colors (RGBA), and general-purpose 4D math
     */
    class alignas(16) vec4
    {
    public:
        /// @brief Default constructor, constructs a zero vector
        constexpr vec4() noexcept;

        /// @brief Constructs all components with the same value
        constexpr vec4(float v) noexcept;

        /// @brief Constructs a vec2 and 0.0f as z and w components
        constexpr vec4(vec2 v) noexcept;

        /// @brief Constructs a vec2 and z, w components
        constexpr vec4(vec2 v, float z, float w) noexcept;

        /// @brief Constructs with 2x vec2
        constexpr vec4(vec2 v1, vec2 v2) noexcept;

        /// @brief Constructs a vec2 and 0.0f as w component
        constexpr vec4(vec3 v) noexcept;

        /// @brief Constructs a vec3 and w component
        constexpr vec4(vec3 v, float w) noexcept;

        /// @brief Constructs a vec4 from individual components
        constexpr vec4(float x, float y, float z, float w) noexcept;

        /// @brief Accesses a component by index [0..3]. Asserts in debug if index is out of bounds
        constexpr float operator[](size_t index) const noexcept;

        /// @brief Accesses a component by index [0..3]. Asserts in debug if index is out of bounds
        constexpr float& operator[](size_t index) noexcept;

        /// @brief Deleted comparison. Use `almost_equal` instead
        bool operator==(const vec4& other) const = delete;

        /// @brief Deleted comparison. Use `almost_equal` instead
        bool operator!=(const vec4& other) const = delete;

        /// @brief Adds another vector to this one
        constexpr vec4& operator+=(const vec4& other) noexcept;

        /// @brief Subtracts another vector from this one
        constexpr vec4& operator-=(const vec4& other) noexcept;

        /// @brief Multiplies this vector by a scalar
        constexpr vec4& operator*=(float scalar) noexcept;

        /// @brief Divides this vector by a scalar. Asserts in debug if `scalar` is zero
        constexpr vec4& operator/=(float scalar) noexcept;

        /// @brief Divides this vector component-wise by another. Asserts in debug if any component of `other` is zero
        constexpr vec4& operator/=(const vec4& other) noexcept;

        /// @brief Checks if this vector is approximately equal to another vector within a given tolerance.
        constexpr bool almost_equal(const vec4 v, float epsilon = k_epsilon6) noexcept
        {
            return math::almost_equal(x, v.x, epsilon) && math::almost_equal(y, v.y, epsilon)
                && math::almost_equal(z, v.z, epsilon) && math::almost_equal(w, v.w, epsilon);
        }

        /// @brief Returns true if all components are zero.
        constexpr bool is_zero() const noexcept
        {
            return x == 0.0f && y == 0.0f && z == 0.0f && w == 0.0f;
        }

        [[nodiscard]] vec4 snapped(float step) const noexcept
        {
            TAV_ASSERT(step > 0.0f);

            const float inv_step = 1.0f / step;
            return {
                std::floor(x * inv_step + 0.5f) * step,
                std::floor(y * inv_step + 0.5f) * step,
                std::floor(z * inv_step + 0.5f) * step,
                std::floor(w * inv_step + 0.5f) * step
            };
        }

        [[nodiscard]] constexpr float min() const noexcept
        {
            return std::min(std::min(x, y), std::min(z, w));
        }

        [[nodiscard]] constexpr float max() const noexcept
        {
            return std::max(std::max(x, y), std::max(z, w));
        }

        /// @brief Sets the components of the vector to the specified values
        constexpr void set(float x, float y, float z, float w) noexcept;

        /// @brief Returns a pointer to the raw float array [x, y, z, w]
        constexpr const float* data() const noexcept;

        /// @brief Returns a pointer to the raw float array [x, y, z, w]
        constexpr float* data() noexcept;

    public:
        union
        {
            vec3 xyz;
            struct
            {
                float x, y, z, w;
            };
            struct
            {
                float r, g, b, a;
            };
        };
    };

    using color = vec4;

    constexpr vec4 operator-(const vec4& v) noexcept;
    constexpr vec4 operator+(const vec4& a, const vec4& b) noexcept;
    constexpr vec4 operator-(const vec4& a, const vec4& b) noexcept;
    constexpr vec4 operator*(const vec4& a, const vec4& b) noexcept;
    constexpr vec4 operator*(const vec4& v, float s) noexcept;
    constexpr vec4 operator*(float s, const vec4& v) noexcept;
    constexpr vec4 operator/(const vec4& a, const vec4& b) noexcept;
    constexpr vec4 operator/(const vec4& v, float s) noexcept;
    constexpr vec4 operator/(float s, const vec4& v) noexcept;

} // namespace tavros::math

#include <tavros/core/math/vec4.inl>

