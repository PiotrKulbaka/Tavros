#pragma once

#include "ogf_animated_model.hpp"
#include "ogf_geometry.hpp"

#include <tavros/renderer/renderer/debug_renderer.hpp>

#include <vector>

// Drawing of the inspected model and picking of its collision shapes
namespace tavros::sandbox::ogf
{
    struct view_settings
    {
        bool show_mesh = true;
        bool show_bones = false;
        bool show_collision = false;
        bool show_aabb = false;
        bool only_selected_mesh = false;
        int  selected_mesh = -1;
        int  selected_bone = -1;
        tavros::math::vec3 position{0.0f};
    };

    struct draw_stats
    {
        std::size_t mesh_triangles = 0;
        std::size_t overlay_triangles = 0;
    };

    /// Collision shape of a bone in the current pose, Tavros space
    struct world_shape
    {
        bone_shape::kind type = bone_shape::kind::none;
        geometry::obb3   box;
        geometry::sphere ball;
        cylinder         tube;
        math::vec3       center = math::vec3(0.0f);
        math::vec3       x = math::vec3(1.0f, 0.0f, 0.0f); // box axes, cylinder: x is the axis
        math::vec3       y = math::vec3(0.0f, 1.0f, 0.0f);
        math::vec3       z = math::vec3(0.0f, 0.0f, 1.0f);
        math::vec3       half = math::vec3(0.0f);
        float            radius = 0.0f;
    };

    inline world_shape make_world_shape(const bone_shape& s, const transform& m) noexcept
    {
        world_shape w;
        w.type = s.type;
        w.center = detail::swap_yz(m.point(s.center));
        switch (s.type) {
        case bone_shape::kind::box:
            w.x = detail::normalized(detail::swap_yz(m.vector(s.axis_x)));
            w.y = detail::normalized(detail::swap_yz(m.vector(s.axis_y)));
            w.z = detail::normalized(detail::swap_yz(m.vector(s.axis_z)));
            w.half = s.half_size;
            w.box = make_obb(w.center, w.x, w.y, w.z, w.half);
            break;
        case bone_shape::kind::sphere:
            w.radius = s.radius;
            w.ball = make_sphere(w.center, w.radius);
            break;
        case bone_shape::kind::cylinder:
            w.x = detail::normalized(detail::swap_yz(m.vector(s.axis_x)));
            w.radius = s.radius;
            w.tube = {w.center, w.x, s.height * 0.5f, s.radius};
            break;
        default:
            break;
        }
        return w;
    }

    /// Returns the bone whose shape is hit first, -1 if nothing is hit
    inline int pick_bone(const animated_model& model, const geometry::ray3& ray)
    {
        const auto& bones = model.bones().bones;
        const auto& pose = model.current_pose();
        if (pose.global.size() != bones.size()) {
            return -1;
        }

        // Broad phase: the box of the model, widened because shapes can stick out of the mesh
        auto box = model.bounds();
        box.min = box.min - math::vec3(0.3f);
        box.max = box.max + math::vec3(0.3f);
        if (!raycast(ray, box)) {
            return -1;
        }

        int   best = -1;
        float best_t = 1e30f;
        for (std::size_t i = 0; i < bones.size(); ++i) {
            const world_shape    w = make_world_shape(bones[i].shape, pose.global[i]);
            std::optional<float> t;
            switch (w.type) {
            case bone_shape::kind::box:
                t = raycast(ray, w.box);
                break;
            case bone_shape::kind::sphere:
                t = raycast(ray, w.ball);
                break;
            case bone_shape::kind::cylinder:
                t = raycast(ray, w.tube);
                break;
            default:
                break;
            }
            if (t && *t < best_t) {
                best_t = *t;
                best = static_cast<int>(i);
            }
        }
        return best;
    }

    class viewer_scene
    {
    public:
        draw_stats draw(renderer::debug_renderer& d, const animated_model& model, const view_settings& view, const math::vec3& eye)
        {
            draw_stats stats;
            m_eye = eye;

            if (view.show_mesh) {
                stats.mesh_triangles = draw_mesh(d, model, view);
            }

            // Everything below is drawn over the model
            d.set_depth_test(renderer::debug_depth_test_mode::none);

            const auto& bones = model.bones().bones;
            const auto& pose = model.current_pose();
            const bool  has_pose = !bones.empty() && pose.global.size() == bones.size();

            if (has_pose && view.show_collision) {
                for (std::size_t i = 0; i < bones.size(); ++i) {
                    const bool selected = static_cast<int>(i) == view.selected_bone;
                    const auto color = selected ? math::color32(255, 150, 30, 150) : math::color32(60, 220, 190, 55);
                    add_shape(make_world_shape(bones[i].shape, pose.global[i]), color);
                }
                stats.overlay_triangles += flush(d);

                collision_lines(model.bones(), pose, [&](const math::vec3& a, const math::vec3& b) {
                    d.line(a, b, math::color32(90, 240, 210, 110));
                });
            }

            if (has_pose && view.show_bones) {
                for (std::size_t i = 0; i < bones.size(); ++i) {
                    const bool selected = static_cast<int>(i) == view.selected_bone;
                    const int  parent = bones[i].parent;
                    add_joint(joint_position(pose, i), selected ? 0.025f : 0.010f, selected);
                    if (parent >= 0) {
                        // The segment belongs to the parent: its vertices move with it
                        add_bone(joint_position(pose, static_cast<std::size_t>(parent)), joint_position(pose, i), parent == view.selected_bone);
                    }
                }
                stats.overlay_triangles += flush(d);
            }

            if (view.show_aabb) {
                const auto box = model.bounds();
                draw_box(d, box.min, box.max, math::color32(255, 220, 60, 255));
            }

            d.set_depth_test(renderer::debug_depth_test_mode::depth_test);
            return stats;
        }

    private:
        struct triangle
        {
            math::vec3    a, b, c, normal;
            math::color32 color;
            float         distance;
        };

        static math::color32 lerp(const math::color32& a, const math::color32& b, float t) noexcept
        {
            const auto mix = [t](std::uint8_t x, std::uint8_t y) {
                return static_cast<std::uint8_t>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
            };
            return math::color32(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
        }

        // Weight: 0 - base, then green, yellow, red
        static math::color32 weight_color(const math::color32& base, float w) noexcept
        {
            if (w <= 0.0f) {
                return base;
            }
            const math::color32 green(40, 200, 80, 255), yellow(245, 220, 50, 255), red(235, 50, 50, 255);
            return w < 0.5f ? lerp(green, yellow, w * 2.0f) : lerp(yellow, red, std::min(1.0f, w * 2.0f - 1.0f));
        }

        std::size_t draw_mesh(renderer::debug_renderer& d, const animated_model& model, const view_settings& view)
        {
            std::size_t count = 0;
            d.set_depth_test(renderer::debug_depth_test_mode::depth_write);

            const auto& meshes = model.source().meshes;
            for (std::size_t m = 0; m < meshes.size(); ++m) {
                const bool selected = static_cast<int>(m) == view.selected_mesh;
                if (view.only_selected_mesh && view.selected_mesh >= 0 && !selected) {
                    continue;
                }
                const math::color32 base = selected && !view.only_selected_mesh ? math::color32(80, 190, 255, 255)
                                                                                : math::color32(180, 180, 185, 255);
                const auto&         vertices = model.skinned_vertices(m);
                const auto          indices = model.indices(m);
                for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
                    const std::size_t ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
                    const auto&       a = vertices[ia];
                    const auto&       b = vertices[ib];
                    const auto&       c = vertices[ic];
                    if (view.selected_bone < 0) {
                        d.triangle(a.position, a.normal, b.position, b.normal, c.position, c.normal, base);
                    } else {
                        d.triangle(
                            a.position, a.normal, weight_color(base, model.bone_weight(m, ia, view.selected_bone)),
                            b.position, b.normal, weight_color(base, model.bone_weight(m, ib, view.selected_bone)),
                            c.position, c.normal, weight_color(base, model.bone_weight(m, ic, view.selected_bone))
                        );
                    }
                    ++count;
                }
            }
            return count;
        }

        // A face of a convex solid: the normal is turned away from `inside`, back faces are dropped
        void add_face(math::vec3 a, math::vec3 b, math::vec3 c, const math::vec3& inside, const math::color32& color)
        {
            math::vec3       n = detail::normalized(detail::cross(b - a, c - a));
            const math::vec3 center = (a + b + c) * (1.0f / 3.0f);
            if (detail::dot(n, center - inside) < 0.0f) {
                std::swap(b, c);
                n = n * -1.0f;
            }
            const math::vec3 to_eye = m_eye - center;
            if (detail::dot(n, to_eye) <= 0.0f) {
                return;
            }
            m_triangles.push_back({a, b, c, n, color, detail::dot(to_eye, to_eye)});
        }

        // There is no depth test over the model, so the triangles go from far to near
        std::size_t flush(renderer::debug_renderer& d)
        {
            std::sort(m_triangles.begin(), m_triangles.end(), [](const triangle& l, const triangle& r) {
                return l.distance > r.distance;
            });
            for (const auto& t : m_triangles) {
                d.triangle(t.a, t.normal, t.b, t.normal, t.c, t.normal, t.color);
            }
            const auto count = m_triangles.size();
            m_triangles.clear();
            return count;
        }

        void add_joint(const math::vec3& p, float r, bool selected)
        {
            const auto color = selected ? math::color32(255, 240, 80, 255) : math::color32(215, 185, 255, 255);
            for (int i = 0; i < 8; ++i) {
                add_face(
                    p + math::vec3((i & 1) ? r : -r, 0.0f, 0.0f),
                    p + math::vec3(0.0f, (i & 2) ? r : -r, 0.0f),
                    p + math::vec3(0.0f, 0.0f, (i & 4) ? r : -r),
                    p, color
                );
            }
        }

        // An elongated octahedron, the wide part is near the start of the bone
        void add_bone(const math::vec3& from, const math::vec3& to, bool selected)
        {
            const math::vec3 axis = to - from;
            const float      length = std::sqrt(detail::dot(axis, axis));
            if (length < 1e-4f) {
                return;
            }
            const math::vec3 dir = axis * (1.0f / length);
            const math::vec3 helper = std::abs(dir.z) < 0.9f ? math::vec3(0.0f, 0.0f, 1.0f) : math::vec3(1.0f, 0.0f, 0.0f);
            const math::vec3 u = detail::normalized(detail::cross(dir, helper));
            const math::vec3 v = detail::cross(dir, u);
            const float      width = std::min(length * 0.14f, 0.035f);
            const math::vec3 mid = from + dir * (length * 0.18f);
            const math::vec3 ring[4] = {mid + u * width, mid + v * width, mid - u * width, mid - v * width};

            const auto dark = selected ? math::color32(255, 170, 20, 255) : math::color32(130, 70, 220, 255);
            const auto light = selected ? math::color32(255, 240, 80, 255) : math::color32(190, 150, 250, 255);
            for (int i = 0; i < 4; ++i) {
                const auto& color = (i & 1) ? light : dark;
                add_face(from, ring[i], ring[(i + 1) % 4], mid, color);
                add_face(to, ring[i], ring[(i + 1) % 4], mid, color);
            }
        }

        void add_shape(const world_shape& s, const math::color32& color)
        {
            constexpr int   k_segments = 14;
            constexpr int   k_rings = 8;
            constexpr float k_pi = 3.14159265359f;

            switch (s.type) {
            case bone_shape::kind::box: {
                const auto corner = [&](int c) {
                    return s.center + s.x * ((c & 1) ? s.half.x : -s.half.x)
                         + s.y * ((c & 2) ? s.half.y : -s.half.y)
                         + s.z * ((c & 4) ? s.half.z : -s.half.z);
                };
                constexpr int k_faces[6][4] = {{1, 3, 7, 5}, {0, 4, 6, 2}, {2, 6, 7, 3}, {0, 1, 5, 4}, {4, 5, 7, 6}, {0, 2, 3, 1}};
                for (const auto& f : k_faces) {
                    add_face(corner(f[0]), corner(f[1]), corner(f[2]), s.center, color);
                    add_face(corner(f[0]), corner(f[2]), corner(f[3]), s.center, color);
                }
                break;
            }
            case bone_shape::kind::sphere: {
                const auto point = [&](int ring, int seg) {
                    const float t = k_pi * static_cast<float>(ring) / k_rings;
                    const float p = 2.0f * k_pi * static_cast<float>(seg) / k_segments;
                    return s.center + math::vec3(std::sin(t) * std::cos(p), std::sin(t) * std::sin(p), std::cos(t)) * s.radius;
                };
                for (int i = 0; i < k_rings; ++i) {
                    for (int j = 0; j < k_segments; ++j) {
                        if (i > 0) {
                            add_face(point(i, j), point(i + 1, j), point(i, j + 1), s.center, color);
                        }
                        if (i + 1 < k_rings) {
                            add_face(point(i, j + 1), point(i + 1, j), point(i + 1, j + 1), s.center, color);
                        }
                    }
                }
                break;
            }
            case bone_shape::kind::cylinder: {
                const math::vec3 helper = std::abs(s.x.x) < 0.9f ? math::vec3(1.0f, 0.0f, 0.0f) : math::vec3(0.0f, 1.0f, 0.0f);
                const math::vec3 u = detail::normalized(detail::cross(s.x, helper));
                const math::vec3 v = detail::cross(s.x, u);
                const math::vec3 top = s.center + s.x * s.tube.half_height;
                const math::vec3 bottom = s.center - s.x * s.tube.half_height;
                const auto       side = [&](int i) {
                    const float a = 2.0f * k_pi * static_cast<float>(i) / k_segments;
                    return (u * std::cos(a) + v * std::sin(a)) * s.radius;
                };
                for (int i = 0; i < k_segments; ++i) {
                    add_face(bottom + side(i), bottom + side(i + 1), top + side(i), s.center, color);
                    add_face(top + side(i), bottom + side(i + 1), top + side(i + 1), s.center, color);
                    add_face(top, top + side(i), top + side(i + 1), s.center, color);
                    add_face(bottom, bottom + side(i), bottom + side(i + 1), s.center, color);
                }
                break;
            }
            default:
                break;
            }
        }

        static void draw_box(renderer::debug_renderer& d, const math::vec3& min, const math::vec3& max, const math::color32& color)
        {
            const auto corner = [&](int c) {
                return math::vec3((c & 1) ? max.x : min.x, (c & 2) ? max.y : min.y, (c & 4) ? max.z : min.z);
            };
            for (int c = 0; c < 8; ++c) {
                for (int bit = 1; bit <= 4; bit <<= 1) {
                    if (!(c & bit)) {
                        d.line(corner(c), corner(c | bit), color);
                    }
                }
            }
        }

        std::vector<triangle> m_triangles; // keeps its capacity between the frames
        math::vec3            m_eye = math::vec3(0.0f);
    };
} // namespace tavros::sandbox::ogf
