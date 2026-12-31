#pragma once

#include <tavros/core/math.hpp>
#include <tavros/core/geometry/aabb3.hpp>
#include <tavros/core/geometry/obb3.hpp>
#include <tavros/core/geometry/ray3.hpp>
#include <tavros/core/geometry/sphere.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// Picking geometry. Everything that depends on the API of the engine types is in the "adapter"
// block: the field names there are assumed, fix only that block if they differ.
namespace tavros::sandbox::ogf
{
    /// Stub: the engine has a capsule, but the bone shapes of X-Ray are cylinders with flat caps
    struct cylinder
    {
        math::vec3 center = math::vec3(0.0f);
        math::vec3 axis = math::vec3(0.0f, 0.0f, 1.0f); // unit length
        float      half_height = 0.0f;
        float      radius = 0.0f;
    };

    // ====================================================================== adapter

    inline geometry::ray3 make_ray(const math::vec3& origin, const math::vec3& direction) noexcept
    {
        geometry::ray3 r;
        r.origin = origin;
        r.direction = direction;
        return r;
    }

    inline geometry::sphere make_sphere(const math::vec3& center, float radius) noexcept
    {
        geometry::sphere s;
        s.center = center;
        s.radius = radius;
        return s;
    }

    inline geometry::obb3 make_obb(const math::vec3& center, const math::vec3& x, const math::vec3& y, const math::vec3& z, const math::vec3& half) noexcept
    {
        geometry::obb3 b;
        b.center = center;
        b.forward = x;
        b.right = y;
        b.up = z;
        // b.half_extents = half;
        return b;
    }

    /// Ray from the eye through a pixel. Camera: position(), forward(), right(), up()
    template<class Camera>
    geometry::ray3 make_mouse_ray(const Camera& camera, float x, float y, float width, float height, float fov_y) noexcept
    {
        const float tan_half = std::tan(fov_y * 0.5f);
        const float sx = (2.0f * x / width - 1.0f) * tan_half * (width / height);
        const float sy = (1.0f - 2.0f * y / height) * tan_half;

        const math::vec3 d = camera.forward() + camera.right() * sx + camera.up() * sy;
        const float      len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        return make_ray(camera.position(), d * (1.0f / len));
    }

    // =============================================================== end of adapter

    namespace detail
    {
        // The part of the ray inside a slab, returns false if it becomes empty
        inline bool clip_slab(float origin, float dir, float min, float max, float& t0, float& t1) noexcept
        {
            if (std::abs(dir) < 1e-8f) {
                return origin >= min && origin <= max;
            }
            float a = (min - origin) / dir;
            float b = (max - origin) / dir;
            if (a > b) {
                std::swap(a, b);
            }
            t0 = std::max(t0, a);
            t1 = std::min(t1, b);
            return t0 <= t1;
        }

        inline float dot_v(const math::vec3& a, const math::vec3& b) noexcept
        {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }
    } // namespace detail

    // All functions return the distance along the ray to the first hit in front of the origin

    inline std::optional<float> raycast(const geometry::ray3& r, const geometry::aabb3& box) noexcept
    {
        float t0 = 0.0f, t1 = 1e30f;
        if (!detail::clip_slab(r.origin.x, r.direction.x, box.min.x, box.max.x, t0, t1)
            || !detail::clip_slab(r.origin.y, r.direction.y, box.min.y, box.max.y, t0, t1)
            || !detail::clip_slab(r.origin.z, r.direction.z, box.min.z, box.max.z, t0, t1)) {
            return std::nullopt;
        }
        return t0;
    }

    inline std::optional<float> raycast(const geometry::ray3& r, const geometry::obb3& box) noexcept
    {
        const math::vec3 rel = r.origin - box.center;
        float            t0 = 0.0f, t1 = 1e30f;
        if (!detail::clip_slab(detail::dot_v(rel, box.forward), detail::dot_v(r.direction, box.forward), -box.half_extents().x, box.half_extents().x, t0, t1)
            || !detail::clip_slab(detail::dot_v(rel, box.right), detail::dot_v(r.direction, box.right), -box.half_extents().y, box.half_extents().y, t0, t1)
            || !detail::clip_slab(detail::dot_v(rel, box.up), detail::dot_v(r.direction, box.up), -box.half_extents().z, box.half_extents().z, t0, t1)) {
            return std::nullopt;
        }
        return t0;
    }

    inline std::optional<float> raycast(const geometry::ray3& r, const geometry::sphere& s) noexcept
    {
        const math::vec3 rel = r.origin - s.center;
        const float      b = detail::dot_v(rel, r.direction);
        const float      c = detail::dot_v(rel, rel) - s.radius * s.radius;
        const float      disc = b * b - c;
        if (disc < 0.0f || (c > 0.0f && b > 0.0f)) {
            return std::nullopt;
        }
        return std::max(0.0f, -b - std::sqrt(disc));
    }

    inline std::optional<float> raycast(const geometry::ray3& r, const cylinder& c) noexcept
    {
        const math::vec3 rel = r.origin - c.center;
        const float      o_along = detail::dot_v(rel, c.axis);
        const float      d_along = detail::dot_v(r.direction, c.axis);

        float t0 = 0.0f, t1 = 1e30f;
        if (!detail::clip_slab(o_along, d_along, -c.half_height, c.half_height, t0, t1)) {
            return std::nullopt;
        }

        // The infinite side surface, in the plane across the axis
        const math::vec3 o = rel - c.axis * o_along;
        const math::vec3 d = r.direction - c.axis * d_along;
        const float      a = detail::dot_v(d, d);
        const float      b = detail::dot_v(o, d);
        const float      k = detail::dot_v(o, o) - c.radius * c.radius;
        if (a < 1e-8f) {
            return k <= 0.0f ? std::optional<float>(t0) : std::nullopt;
        }
        const float disc = b * b - a * k;
        if (disc < 0.0f) {
            return std::nullopt;
        }
        const float root = std::sqrt(disc);
        t0 = std::max(t0, (-b - root) / a);
        t1 = std::min(t1, (-b + root) / a);
        return t0 <= t1 ? std::optional<float>(t0) : std::nullopt;
    }
} // namespace tavros::sandbox::ogf
