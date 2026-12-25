#pragma once

#include <tavros/core/math/vec2.hpp>

namespace tavros::math
{

    /**
     * @brief Three-dimensional vector of floats
     *
     * Provides basic arithmetic operations, dot product,
     * linear interpolation, and direct access to components
     * Can be used for positions, colors (RGB), and general-purpose 3D math
     */
    class vec3
    {
    public:
        /// @brief Default constructor, constructs a zero vector
        constexpr vec3() noexcept;

        /// @brief Constructs all components with the same value
        constexpr vec3(float v) noexcept;

        /// @brief Constructs a vec2 and 0.0f as z component
        constexpr vec3(vec2 v) noexcept;

        /// @brief Constructs a vec2 and z component
        constexpr vec3(vec2 v, float z) noexcept;

        /// @brief Constructs a vec3 from individual components
        constexpr vec3(float x, float y, float z) noexcept;

        /// Accesses a component by index [0..2]. Asserts in debug if index is out of bounds
        constexpr float operator[](size_t index) const noexcept;

        /// Accesses a component by index [0..2]. Asserts in debug if index is out of bounds
        constexpr float& operator[](size_t index) noexcept;

        /// Deleted comparison. Use `almost_equal` instead
        bool operator==(const vec3& other) const = delete;

        /// Deleted comparison. Use `almost_equal` instead
        bool operator!=(const vec3& other) const = delete;

        /// @brief Adds another vector to this one
        constexpr vec3& operator+=(const vec3& other) noexcept;

        /// @brief Subtracts another vector from this one
        constexpr vec3& operator-=(const vec3& other) noexcept;

        /// @brief Multiplies this vector by a scalar
        constexpr vec3& operator*=(float scalar) noexcept;

        /// @brief Divides this vector by a scalar. Asserts in debug if `scalar` is zero
        constexpr vec3& operator/=(float scalar) noexcept;

        /// @brief Divides this vector component-wise by another. Asserts in debug if any component of `other` is zero
        constexpr vec3& operator/=(const vec3& other) noexcept;

        /// @brief Checks if this vector is approximately equal to another vector within a given tolerance.
        constexpr bool almost_equal(const vec3 v, float epsilon = k_epsilon6) noexcept
        {
            return math::almost_equal(x, v.x, epsilon) && math::almost_equal(y, v.y, epsilon) && math::almost_equal(z, v.z, epsilon);
        }

        /// @brief Returns true if all components are zero.
        constexpr bool is_zero() const noexcept
        {
            return x == 0.0f && y == 0.0f && z == 0.0f;
        }

        /// @brief Returns the length (magnitude) of the vector
        float length() const noexcept
        {
            return sqrt(x * x + y * y + z * z);
        }

        /// @brief Returns the squared length of the vector
        constexpr float sq_length() const noexcept
        {
            return x * x + y * y + z * z;
        }

        [[nodiscard]] vec3 snapped(float step) const noexcept
        {
            TAV_ASSERT(step > 0.0f);

            const float inv_step = 1.0f / step;
            return {
                std::floor(x * inv_step + 0.5f) * step,
                std::floor(y * inv_step + 0.5f) * step,
                std::floor(z * inv_step + 0.5f) * step
            };
        }

        [[nodiscard]] constexpr float min() const noexcept
        {
            return std::min(std::min(x, y), z);
        }

        [[nodiscard]] constexpr float max() const noexcept
        {
            return std::max(std::max(x, y), z);
        }

        /// @brief Sets the components of the vector to the specified values
        constexpr void set(float x, float y, float z) noexcept;

        /// @brief Returns a pointer to the raw float array [x, y, z]
        constexpr const float* data() const noexcept;

        /// @brief Returns a pointer to the raw float array [x, y, z]
        constexpr float* data() noexcept;

    public:
        union
        {
            vec2 xy;
            struct
            {
                float x, y, z;
            };
            struct
            {
                float r, g, b;
            };
            struct
            {
                float u, v, d;
            };
        };
    };

    constexpr vec3 operator-(const vec3& v) noexcept;
    constexpr vec3 operator+(const vec3& a, const vec3& b) noexcept;
    constexpr vec3 operator-(const vec3& a, const vec3& b) noexcept;
    constexpr vec3 operator*(const vec3& a, const vec3& b) noexcept;
    constexpr vec3 operator*(const vec3& v, float s) noexcept;
    constexpr vec3 operator*(float s, const vec3& v) noexcept;
    constexpr vec3 operator/(const vec3& a, const vec3& b) noexcept;
    constexpr vec3 operator/(const vec3& v, float s) noexcept;
    constexpr vec3 operator/(float s, const vec3& v) noexcept;

} // namespace tavros::math

#include <tavros/core/math/vec3.inl>
