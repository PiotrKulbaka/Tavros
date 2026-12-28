#pragma once
// Подключать в main.cpp ПОСЛЕ namespace tavros::renderer::dbg (нужны solid_box, wire_box, norm3 и т.д.)

#include <algorithm>
#include <cmath>
#include <vector>

#include <tavros/core/math.hpp>

using namespace tavros::math;
using namespace tavros::renderer;

namespace game
{
    using namespace tavros::renderer::dbg;
    using namespace tavros::renderer;
    using tavros::renderer::debug_depth_test_mode;
    using tavros::renderer::debug_renderer;
    using key = tavros::input::keyboard_key;
    using mb = tavros::input::mouse_button;

    constexpr float k_eye = 1.7f, k_radius = 0.35f, k_arena = 25.0f;
    constexpr float k_tan_half_fov = 0.7002f; // tan(70 / 2), как в handle_window_resize

    struct box_t
    {
        vec3  c, h; // центр и половинные размеры
        bool  target;
        float hue;
    };

    struct debris_t
    {
        vec3  p, v;
        float life, hue;
    };

    // Луч против AABB, t - расстояние до входа
    inline bool ray_box(vec3 o, vec3 d, const box_t& b, float& t)
    {
        const float ro[3] = {o.x, o.y, o.z}, rd[3] = {d.x, d.y, d.z};
        const float c[3] = {b.c.x, b.c.y, b.c.z}, h[3] = {b.h.x, b.h.y, b.h.z};
        float       t0 = 0.0f, t1 = 1000.0f;
        for (int i = 0; i < 3; ++i) {
            const float inv = 1.0f / (std::abs(rd[i]) < 1e-6f ? 1e-6f : rd[i]);
            float       a = (c[i] - h[i] - ro[i]) * inv, e = (c[i] + h[i] - ro[i]) * inv;
            if (a > e) {
                std::swap(a, e);
            }
            t0 = std::max(t0, a);
            t1 = std::min(t1, e);
        }
        t = t0;
        return t0 <= t1;
    }

    class shooter
    {
    public:
        vec3 eye{-18.0f, 0.0f, k_eye};
        vec3 forward{1.0f, 0.0f, 0.0f};
        int  score = 0, shots = 0, wave = 0;

        shooter()
        {
            // Уступы разной высоты: на них можно запрыгивать
            for (int i = 0; i < 4; ++i) {
                const float h = 0.4f * static_cast<float>(i + 1);
                add({-6.0f + 3.0f * i, 8.0f, h}, {1.5f, 2.0f, h}, false, 0.6f);
            }
            add({0.0f, -5.0f, 1.0f}, {0.5f, 4.0f, 1.0f}, false, 0.6f);
            add({9.0f, 2.0f, 0.5f}, {2.0f, 2.0f, 0.5f}, false, 0.6f);
            spawn_wave();
        }

        template<typename Input>
        void update(const Input& in, float dt)
        {
            dt = std::min(dt, 0.05f);

            // Обзор: ПКМ + мышь или стрелки
            const auto m = in.mouse_pos();
            const bool look = in.is_mouse_button_held(mb::right);
            if (look && m_was_look) {
                m_yaw -= (m.x - m_mx) * 0.004f;
                m_pitch -= (m.y - m_my) * 0.004f;
            }
            m_was_look = look;
            m_mx = m.x;
            m_my = m.y;
            m_yaw += (in.is_key_held(key::k_left) - in.is_key_held(key::k_right)) * 2.0f * dt;
            m_pitch += (in.is_key_held(key::k_up) - in.is_key_held(key::k_down)) * 1.5f * dt;
            m_pitch = std::clamp(m_pitch, -1.5f, 1.5f);

            forward = vec3(std::cos(m_yaw) * std::cos(m_pitch), std::sin(m_yaw) * std::cos(m_pitch), std::sin(m_pitch));
            const vec3 right(std::sin(m_yaw), -std::cos(m_yaw), 0.0f);
            const vec3 up = cross(right, forward);

            // Ходьба, оси проверяются по отдельности, чтобы скользить вдоль стен
            const vec3  flat(std::cos(m_yaw), std::sin(m_yaw), 0.0f);
            const float f = static_cast<float>(in.is_key_held(key::k_W) - in.is_key_held(key::k_S));
            const float s = static_cast<float>(in.is_key_held(key::k_D) - in.is_key_held(key::k_A));
            const vec3  step = (flat * f + right * s) * (7.0f * dt);
            float       feet = eye.z - k_eye;

            const float nx = std::clamp(eye.x + step.x, -k_arena, k_arena);
            if (!blocked(nx, eye.y, feet)) {
                eye.x = nx;
            }
            const float ny = std::clamp(eye.y + step.y, -k_arena, k_arena);
            if (!blocked(eye.x, ny, feet)) {
                eye.y = ny;
            }

            // Гравитация и прыжок
            const float ground = ground_at(eye.x, eye.y, feet);
            if (feet <= ground + 0.01f && in.is_key_just_pressed(key::k_space)) {
                m_vz = 7.0f;
            }
            m_vz -= 18.0f * dt;
            feet += m_vz * dt;
            if (feet <= ground) {
                feet = ground;
                m_vz = 0.0f;
            }
            eye.z = feet + k_eye;

            // Прицел там, где курсор
            const auto  size = in.window_size();
            const float w = static_cast<float>(std::max<int>(size.width, 1));
            const float h = static_cast<float>(std::max<int>(size.height, 1));
            const float sx = (2.0f * m.x / w - 1.0f) * k_tan_half_fov * (w / h);
            const float sy = (1.0f - 2.0f * m.y / h) * k_tan_half_fov;
            m_aim = norm3(forward + right * sx + up * sy);

            const bool fire = in.is_mouse_button_held(mb::left);
            m_cooldown -= dt;
            if (fire && !m_was_fire && m_cooldown <= 0.0f) {
                shoot(right, up);
            }
            m_was_fire = fire;

            m_tracer -= dt;
            for (auto& p : m_debris) {
                p.v.z -= 12.0f * dt;
                p.p = p.p + p.v * dt;
                p.life -= dt;
                if (p.p.z < 0.05f) {
                    p.p.z = 0.05f;
                    p.v = p.v * 0.6f;
                    p.v.z = std::abs(p.v.z);
                }
            }
            std::erase_if(m_debris, [](const debris_t& p) { return p.life <= 0.0f; });
        }

        void draw(debug_renderer& d) const
        {
            d.set_depth_test(debug_depth_test_mode::depth_write);
            for (const auto& b : m_boxes) {
                col faces[6];
                for (int i = 0; i < 6; ++i) {
                    faces[i] = hsv(b.hue, b.target ? 0.8f : 0.15f, 1.0f - 0.09f * i);
                }
                solid_box(d, b.c, b.h, faces);
                wire_box(d, b.c, b.h * 1.004f, rgba(0.05f, 0.05f, 0.05f));
            }
            for (const auto& p : m_debris) {
                col faces[6];
                rainbow_faces(faces);
                for (auto& face : faces) {
                    face = hsv(p.hue, 0.8f);
                }
                const float r = 0.12f * std::min(p.life, 1.0f);
                solid_box(d, p.p, vec3(r, r, r), faces);
            }
            if (m_tracer > 0.0f) {
                d.line(m_from, m_to, rgba(1.0f, 0.9f, 0.3f));
            }

            // Перекрестие
            d.set_depth_test(debug_depth_test_mode::none);
            vec3 u, v;
            basis_from_normal(m_aim, u, v);
            const vec3 c = eye + m_aim;
            const col  white = rgba(1.0f, 1.0f, 1.0f);
            d.line(c - u * 0.015f, c + u * 0.015f, white);
            d.line(c - v * 0.015f, c + v * 0.015f, white);
            d.set_depth_test(debug_depth_test_mode::depth_test);
        }

    private:
        void add(vec3 c, vec3 h, bool target, float hue)
        {
            m_boxes.push_back({c, h, target, hue});
        }

        void spawn_wave()
        {
            ++wave;
            for (int i = 0; i < 15; ++i) {
                const uint32 seed = static_cast<uint32>(wave * 100 + i * 3);
                const float  r = 0.35f + 0.4f * hash01(seed);
                const float  x = -8.0f + 30.0f * hash01(seed + 1);
                const float  y = -20.0f + 40.0f * hash01(seed + 2);
                add({x, y, ground_at(x, y, 100.0f) + r}, {r, r, r}, true, hash01(seed + 7));
            }
        }

        bool over(const box_t& b, float x, float y) const
        {
            return std::abs(x - b.c.x) < b.h.x + k_radius && std::abs(y - b.c.y) < b.h.y + k_radius;
        }

        // Ступеньки до 0.5 м преодолеваются без прыжка
        bool blocked(float x, float y, float feet) const
        {
            return std::any_of(m_boxes.begin(), m_boxes.end(), [&](const box_t& b) {
                return over(b, x, y) && b.c.z + b.h.z > feet + 0.5f && b.c.z - b.h.z < feet + k_eye;
            });
        }

        float ground_at(float x, float y, float feet) const
        {
            float g = 0.0f;
            for (const auto& b : m_boxes) {
                const float top = b.c.z + b.h.z;
                if (over(b, x, y) && top <= feet + 0.5f) {
                    g = std::max(g, top);
                }
            }
            return g;
        }

        void shoot(vec3 right, vec3 up)
        {
            ++shots;
            m_cooldown = 0.15f;
            m_tracer = 0.06f;

            int   hit = -1;
            float best = 100.0f, t = 0.0f;
            for (int i = 0; i < static_cast<int>(m_boxes.size()); ++i) {
                if (ray_box(eye, m_aim, m_boxes[i], t) && t < best) {
                    best = t;
                    hit = i;
                }
            }
            m_from = eye + forward * 0.5f + right * 0.25f - up * 0.2f;
            m_to = eye + m_aim * best;

            if (hit < 0 || !m_boxes[hit].target) {
                return;
            }
            const box_t b = m_boxes[hit];
            for (uint32 i = 0; i < 24; ++i) {
                const uint32 seed = static_cast<uint32>(shots) * 97 + i * 5;
                const vec3   v(hash01(seed) * 8.0f - 4.0f, hash01(seed + 1) * 8.0f - 4.0f, hash01(seed + 2) * 6.0f);
                m_debris.push_back({b.c, v, 0.6f + hash01(seed + 3), b.hue});
            }
            m_boxes.erase(m_boxes.begin() + hit);
            ++score;
            if (std::none_of(m_boxes.begin(), m_boxes.end(), [](const box_t& x) { return x.target; })) {
                spawn_wave();
            }
        }

        std::vector<box_t>    m_boxes;
        std::vector<debris_t> m_debris;
        vec3                  m_aim{1.0f, 0.0f, 0.0f}, m_from{0.0f, 0.0f, 0.0f}, m_to{0.0f, 0.0f, 0.0f};
        float                 m_yaw = 0.0f, m_pitch = 0.0f, m_vz = 0.0f, m_cooldown = 0.0f, m_tracer = 0.0f;
        float                 m_mx = 0.0f, m_my = 0.0f;
        bool                  m_was_look = false, m_was_fire = false;
    };
} // namespace game