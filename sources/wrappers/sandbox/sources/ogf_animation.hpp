#pragma once

#include "ogf_loader.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

// Skeleton, motions (.ogf / .omf), pose evaluation and CPU skinning.
// All bone math is done in X-Ray space. Only the results (skin matrices, joints) are converted to Tavros.
namespace tavros::sandbox::ogf
{
    constexpr float k_sample_fps = 30.0f;

    struct quat
    {
        float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
    };

    // Affine transform: columns are the images of the basis vectors, then translation
    struct transform
    {
        math::vec3 x = math::vec3(1.0f, 0.0f, 0.0f);
        math::vec3 y = math::vec3(0.0f, 1.0f, 0.0f);
        math::vec3 z = math::vec3(0.0f, 0.0f, 1.0f);
        math::vec3 t = math::vec3(0.0f, 0.0f, 0.0f);

        math::vec3 vector(const math::vec3& v) const noexcept
        {
            return x * v.x + y * v.y + z * v.z;
        }

        math::vec3 point(const math::vec3& p) const noexcept
        {
            return vector(p) + t;
        }
    };

    // a * b: b is applied first
    inline transform mul(const transform& a, const transform& b) noexcept
    {
        return {a.vector(b.x), a.vector(b.y), a.vector(b.z), a.point(b.t)};
    }

    // Collision shape of a bone, in bone space (X-Ray)
    struct bone_shape
    {
        enum class kind : std::uint16_t
        {
            none = 0,
            box = 1,
            sphere = 2,
            cylinder = 3,
        };

        kind       type = kind::none;
        math::vec3 center = math::vec3(0.0f);
        math::vec3 axis_x = math::vec3(0.0f); // box axes; cylinder: axis_x is the direction
        math::vec3 axis_y = math::vec3(0.0f);
        math::vec3 axis_z = math::vec3(0.0f);
        math::vec3 half_size = math::vec3(0.0f);
        float      radius = 0.0f;
        float      height = 0.0f;
    };

    struct bone
    {
        std::string   name; // lower case
        int           parent = -1;
        transform     bind_local;
        transform     inverse_bind;                      // model space -> bone space
        bone_shape    shape;
        std::string   material;                          // game material, e.g. "creatures\\human"
        std::uint32_t joint_type = 0;                    // 0 rigid, 1 cloth, 2 joint, 3 wheel, 4 none, 5 slider
        float         mass = 0.0f;
        math::vec3    center_of_mass = math::vec3(0.0f); // bone space (X-Ray)
    };

    struct skeleton
    {
        std::vector<bone> bones; // in file order, vertices refer to these indices
        std::vector<int>  order; // parents always come before children
    };

    // Keys of one bone, already dequantized. A single key means "constant"
    struct track
    {
        std::vector<quat>       rotations;
        std::vector<math::vec3> translations;
    };

    struct motion
    {
        std::string        name;
        std::uint32_t      frame_count = 0;
        float              speed = 1.0f;
        bool               stop_at_end = false;
        bool               fx = false; // additive in the game, here it is played as a regular motion
        std::vector<track> tracks;     // one per skeleton bone

        float duration() const noexcept
        {
            return frame_count > 1 ? static_cast<float>(frame_count - 1) / k_sample_fps : 0.0f;
        }
    };

    struct pose
    {
        std::vector<transform> global; // bone space -> model space (X-Ray)
        std::vector<transform> skin;   // bind pose -> animated pose (Tavros), ready for skinning
    };

    namespace detail
    {
        // Sequential reader. After the first failure everything reads as zero and ok is false
        struct reader
        {
            bytes       src;
            std::size_t pos = 0;
            bool        ok = true;

            template<class T>
            T get() noexcept
            {
                T value{};
                if (ok && src.read(pos, value)) {
                    pos += sizeof(T);
                } else {
                    ok = false;
                }
                return value;
            }

            void skip(std::size_t n) noexcept
            {
                if (ok && n <= src.size - pos) {
                    pos += n;
                } else {
                    ok = false;
                }
            }

            math::vec3 vec3() noexcept
            {
                const float x = get<float>(), y = get<float>(), z = get<float>();
                return math::vec3(x, y, z);
            }

            // Zero terminated string, lower cased
            std::string string()
            {
                std::string s;
                for (char c = get<char>(); ok && c != '\0'; c = get<char>()) {
                    s.push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c);
                }
                return s;
            }

            // String terminated by "\r\n" (used only by motion marks)
            void skip_line() noexcept
            {
                char c = get<char>();
                while (ok && c != '\r' && c != '\n') {
                    c = get<char>();
                }
                while (ok && pos < src.size && (src.data[pos] == '\r' || src.data[pos] == '\n')) {
                    ++pos;
                }
            }
        };

        // The same as Fmatrix::setXYZi() in X-Ray
        inline transform from_xyzi(const math::vec3& angles) noexcept
        {
            const float h = -angles.y, p = -angles.x, b = -angles.z;
            const float sh = std::sin(h), ch = std::cos(h);
            const float sp = std::sin(p), cp = std::cos(p);
            const float sb = std::sin(b), cb = std::cos(b);
            const float cc = ch * cb, cs = ch * sb, sc = sh * cb, ss = sh * sb;

            transform r;
            r.x = math::vec3(cc - sp * ss, -cp * sb, sp * cs + sc);
            r.y = math::vec3(sp * sc + cs, cp * cb, ss - sp * cc);
            r.z = math::vec3(-cp * sh, sp, cp * ch);
            return r;
        }

        // The same as Fmatrix::mk_xform() in X-Ray
        inline transform from_quat(const quat& q, const math::vec3& t) noexcept
        {
            const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
            const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
            const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;

            transform r;
            r.x = math::vec3(1.0f - 2.0f * (yy + zz), 2.0f * (xy - wz), 2.0f * (xz + wy));
            r.y = math::vec3(2.0f * (xy + wz), 1.0f - 2.0f * (xx + zz), 2.0f * (yz - wx));
            r.z = math::vec3(2.0f * (xz - wy), 2.0f * (yz + wx), 1.0f - 2.0f * (xx + yy));
            r.t = t;
            return r;
        }

        inline float dot(const math::vec3& a, const math::vec3& b) noexcept
        {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }

        // Only for rotation + translation
        inline transform inverse_rigid(const transform& m) noexcept
        {
            transform r;
            r.x = math::vec3(m.x.x, m.y.x, m.z.x);
            r.y = math::vec3(m.x.y, m.y.y, m.z.y);
            r.z = math::vec3(m.x.z, m.y.z, m.z.z);
            r.t = math::vec3(-math::dot(m.x, m.t), -math::dot(m.y, m.t), -math::dot(m.z, m.t));
            return r;
        }

        inline math::vec3 swap_yz(const math::vec3& v) noexcept
        {
            return math::vec3(v.x, v.z, v.y);
        }

        // S * m * S, where S swaps Y and Z
        inline transform to_tavros(const transform& m) noexcept
        {
            return {swap_yz(m.x), swap_yz(m.z), swap_yz(m.y), swap_yz(m.t)};
        }

        inline quat slerp(const quat& a, const quat& b, float f) noexcept
        {
            float cosom = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
            float sign = 1.0f;
            if (cosom < 0.0f) {
                cosom = -cosom;
                sign = -1.0f;
            }
            float s0 = 1.0f - f, s1 = f;
            if (1.0f - cosom > 1e-5f) {
                const float omega = std::acos(cosom);
                const float inv_sin = 1.0f / std::sin(omega);
                s0 = std::sin((1.0f - f) * omega) * inv_sin;
                s1 = std::sin(f * omega) * inv_sin;
            }
            s1 *= sign;
            return {s0 * a.x + s1 * b.x, s0 * a.y + s1 * b.y, s0 * a.z + s1 * b.z, s0 * a.w + s1 * b.w};
        }

        // u16 type, u16 flags, box (60 bytes), sphere (16), cylinder (32)
        inline bone_shape read_shape(reader& r) noexcept
        {
            bone_shape s;
            s.type = static_cast<bone_shape::kind>(r.get<std::uint16_t>());
            r.skip(2); // flags

            const math::vec3 box_x = r.vec3(), box_y = r.vec3(), box_z = r.vec3();
            const math::vec3 box_center = r.vec3(), box_half = r.vec3();
            const math::vec3 sphere_center = r.vec3();
            const float      sphere_radius = r.get<float>();
            const math::vec3 cyl_center = r.vec3(), cyl_direction = r.vec3();
            const float      cyl_height = r.get<float>(), cyl_radius = r.get<float>();

            switch (s.type) {
            case bone_shape::kind::box:
                s.center = box_center;
                s.axis_x = box_x;
                s.axis_y = box_y;
                s.axis_z = box_z;
                s.half_size = box_half;
                break;
            case bone_shape::kind::sphere:
                s.center = sphere_center;
                s.radius = sphere_radius;
                break;
            case bone_shape::kind::cylinder:
                s.center = cyl_center;
                s.axis_x = cyl_direction;
                s.height = cyl_height;
                s.radius = cyl_radius;
                break;
            default:
                s.type = bone_shape::kind::none;
                break;
            }
            return s;
        }

        inline math::vec3 cross(const math::vec3& a, const math::vec3& b) noexcept
        {
            return math::vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
        }

        inline math::vec3 normalized(const math::vec3& v) noexcept
        {
            const float len = std::sqrt(math::dot(v, v));
            return len > 1e-6f ? v * (1.0f / len) : math::vec3(0.0f, 1.0f, 0.0f);
        }

        inline quat read_quat(reader& r) noexcept
        {
            constexpr float k = 1.0f / 32767.0f;
            const float     x = r.get<std::int16_t>() * k;
            const float     y = r.get<std::int16_t>() * k;
            const float     z = r.get<std::int16_t>() * k;
            const float     w = r.get<std::int16_t>() * k;
            return {x, y, z, w};
        }

        // Keys of one bone in one motion
        inline track read_track(reader& r, std::uint32_t frames)
        {
            constexpr std::uint8_t k_t_present = 1, k_r_absent = 2, k_t_16bit = 4;

            track      t;
            const auto flags = r.get<std::uint8_t>();

            std::uint32_t r_count = 1;
            if (!(flags & k_r_absent)) {
                r.skip(4); // crc
                r_count = frames;
            }
            t.rotations.reserve(r_count);
            for (std::uint32_t i = 0; i < r_count && r.ok; ++i) {
                t.rotations.push_back(read_quat(r));
            }

            if (!(flags & k_t_present)) {
                t.translations.push_back(r.vec3());
                return t;
            }

            r.skip(4); // crc
            // The keys are followed by scale and offset, so read them first
            const std::size_t key_size = (flags & k_t_16bit) ? 6 : 3;
            reader            keys = r;
            r.skip(key_size * frames);
            const math::vec3 scale = r.vec3();
            const math::vec3 offset = r.vec3();

            t.translations.reserve(frames);
            for (std::uint32_t i = 0; i < frames && r.ok; ++i) {
                float v[3];
                for (float& c : v) {
                    c = (flags & k_t_16bit) ? static_cast<float>(keys.get<std::int16_t>())
                                            : static_cast<float>(keys.get<std::int8_t>());
                }
                t.translations.emplace_back(v[0] * scale.x + offset.x, v[1] * scale.y + offset.y, v[2] * scale.z + offset.z);
            }
            return t;
        }
    } // namespace detail

    /**
     * @brief Loads bones and the bind pose from a skeletal .ogf.
     * @return nullptr on success, otherwise a description of the error (`out` is left empty).
     */
    inline const char* load_skeleton(const void* data, std::size_t size, skeleton& out, bool collision = true)
    {
        out = {};
        const detail::bytes file{static_cast<const std::uint8_t*>(data), size};
        detail::bytes       names, ik;
        if (!data || !detail::find_chunk(file, detail::chunk_bone_names, names)) {
            return "model has no skeleton";
        }
        if (!detail::find_chunk(file, detail::chunk_ikdata, ik)) {
            return "model has no bind pose (IK data chunk)";
        }

        detail::reader r{names};
        const auto     count = r.get<std::uint32_t>();
        if (count == 0 || count > 1024) {
            return "bad bone count";
        }

        skeleton                 sk;
        std::vector<std::string> parents;
        for (std::uint32_t i = 0; i < count && r.ok; ++i) {
            bone b;
            b.name = r.string();
            parents.push_back(r.string());
            r.skip(60); // oriented bounding box
            sk.bones.push_back(std::move(b));
        }
        if (!r.ok) {
            return "truncated bone list";
        }

        for (std::uint32_t i = 0; i < count; ++i) {
            if (parents[i].empty()) {
                continue;
            }
            for (std::uint32_t j = 0; j < count; ++j) {
                if (sk.bones[j].name == parents[i]) {
                    sk.bones[i].parent = static_cast<int>(j);
                    break;
                }
            }
            if (sk.bones[i].parent < 0) {
                return "parent bone not found";
            }
        }

        detail::reader k{ik};
        for (auto& b : sk.bones) {
            const auto version = k.get<std::uint32_t>();
            b.material = k.string();
            if (collision) {
                b.shape = detail::read_shape(k); // 112 bytes
            } else {
                k.skip(112);
            }
            b.joint_type = k.get<std::uint32_t>();
            k.skip(48 + 4 + 4 + 4 + 4 + 4); // limits, spring, damping, flags, break force and torque
            k.skip(version > 0 ? 4 : 0);    // friction
            const math::vec3 rotation = k.vec3();
            const math::vec3 position = k.vec3();
            b.mass = k.get<float>();
            b.center_of_mass = k.vec3();

            b.bind_local = detail::from_xyzi(rotation);
            b.bind_local.t = position;
        }
        if (!k.ok) {
            return "truncated IK data";
        }

        // Parents first
        std::vector<bool> done(count, false);
        while (sk.order.size() < count) {
            const std::size_t before = sk.order.size();
            for (std::uint32_t i = 0; i < count; ++i) {
                const int parent = sk.bones[i].parent;
                if (!done[i] && (parent < 0 || done[parent])) {
                    done[i] = true;
                    sk.order.push_back(static_cast<int>(i));
                }
            }
            if (sk.order.size() == before) {
                return "bone hierarchy has a cycle";
            }
        }

        std::vector<transform> global(count);
        for (int i : sk.order) {
            auto& b = sk.bones[i];
            global[i] = b.parent < 0 ? b.bind_local : mul(global[b.parent], b.bind_local);
            b.inverse_bind = detail::inverse_rigid(global[i]);
        }

        out = std::move(sk);
        return nullptr;
    }

    /**
     * @brief Returns names of the external motion files referenced by an .ogf,
     * relative to the meshes folder, without ".omf". A name may contain a "*" wildcard.
     */
    inline std::vector<std::string> motion_refs(const void* data, std::size_t size)
    {
        std::vector<std::string> refs;
        const detail::bytes      file{static_cast<const std::uint8_t*>(data), size};
        detail::bytes            chunk;
        if (!data) {
            return refs;
        }
        if (detail::find_chunk(file, detail::chunk_motion_refs, chunk)) {
            // Comma separated list
            detail::reader    r{chunk};
            const std::string list = r.string() + ',';
            std::string       name;
            for (char c : list) {
                if (c == ',') {
                    if (!name.empty()) {
                        refs.push_back(std::move(name));
                    }
                    name.clear();
                } else if (c != ' ') {
                    name.push_back(c);
                }
            }
        } else if (detail::find_chunk(file, detail::chunk_motion_refs2, chunk)) {
            detail::reader r{chunk};
            const auto     count = r.get<std::uint32_t>();
            for (std::uint32_t i = 0; i < count && r.ok; ++i) {
                refs.push_back(r.string());
            }
        }
        return refs;
    }

    /**
     * @brief Appends motions from an .omf file (or from an .ogf with embedded motions) to `out`.
     * @return nullptr on success, otherwise a description of the error (`out` is not changed).
     */
    inline const char* load_motions(const void* data, std::size_t size, const skeleton& sk, std::vector<motion>& out)
    {
        const detail::bytes file{static_cast<const std::uint8_t*>(data), size};
        detail::bytes       params, motions, chunk;
        bool                compressed = false;
        if (!data || !detail::find_chunk(file, detail::chunk_smparams, params, &compressed)
            || !detail::find_chunk(file, detail::chunk_motions, motions, &compressed)) {
            return compressed ? "compressed chunks are not supported" : "no motions in the file";
        }

        const std::size_t bone_count = sk.bones.size();
        detail::reader    r{params};

        const auto version = r.get<std::uint16_t>();
        if (version > 4) {
            return "unsupported motion version";
        }

        // Bone partitions. Also they tell which bone the i-th track of a motion belongs to
        std::vector<int> remap(bone_count, -1);
        std::size_t      listed = 0;
        const auto       part_count = r.get<std::uint16_t>();
        for (std::uint16_t p = 0; p < part_count && r.ok; ++p) {
            r.string(); // partition name
            const auto n = r.get<std::uint16_t>();
            for (std::uint16_t i = 0; i < n && r.ok; ++i) {
                const std::string name = r.string();
                const auto        index = r.get<std::uint32_t>();
                const auto        it = std::find_if(sk.bones.begin(), sk.bones.end(), [&](const bone& b) { return b.name == name; });
                if (it == sk.bones.end() || index >= bone_count) {
                    return "motions were made for another skeleton";
                }
                remap[index] = static_cast<int>(it - sk.bones.begin());
                ++listed;
            }
        }
        if (listed != bone_count || std::find(remap.begin(), remap.end(), -1) != remap.end()) {
            return "bone count differs from the skeleton";
        }

        struct definition
        {
            std::string   name;
            std::uint32_t flags = 0;
            float         speed = 1.0f;
        };
        std::vector<definition> defs(r.get<std::uint16_t>());
        for (auto& d : defs) {
            d.name = r.string();
            d.flags = r.get<std::uint32_t>();
            r.skip(4);  // bone or partition, motion index
            d.speed = r.get<float>();
            r.skip(12); // power, accrue, falloff
            if (version >= 4) {
                const auto mark_count = r.get<std::uint32_t>();
                for (std::uint32_t i = 0; i < mark_count && r.ok; ++i) {
                    r.skip_line();
                    const auto intervals = r.get<std::uint32_t>();
                    r.skip(static_cast<std::size_t>(intervals) * 8);
                }
            }
        }
        if (!r.ok) {
            return "truncated motion parameters";
        }

        std::uint32_t motion_count = 0;
        if (!detail::find_chunk(motions, 0, chunk) || !chunk.read(0, motion_count)) {
            return "no motion count";
        }

        std::vector<motion> loaded;
        for (std::uint32_t i = 0; i < motion_count; ++i) {
            if (!detail::find_chunk(motions, i + 1, chunk, &compressed)) {
                return compressed ? "compressed chunks are not supported" : "missing motion chunk";
            }
            detail::reader m{chunk};
            motion         mo;
            mo.name = m.string();
            mo.frame_count = m.get<std::uint32_t>();
            if (mo.frame_count == 0 || mo.frame_count > 100000) {
                return "bad frame count";
            }
            for (const auto& d : defs) {
                if (d.name == mo.name) {
                    mo.fx = (d.flags & 1u) != 0;
                    mo.stop_at_end = (d.flags & 2u) != 0;
                    mo.speed = d.speed;
                    break;
                }
            }
            mo.tracks.resize(bone_count);
            for (std::size_t b = 0; b < bone_count; ++b) {
                mo.tracks[remap[b]] = detail::read_track(m, mo.frame_count);
            }
            if (!m.ok) {
                return "truncated motion";
            }
            loaded.push_back(std::move(mo));
        }

        for (auto& mo : loaded) {
            out.push_back(std::move(mo));
        }
        return nullptr;
    }

    /**
     * @brief Evaluates the pose at `time` seconds. With m == nullptr gives the bind pose.
     * The motion must be loaded for this skeleton.
     */
    inline void evaluate(const skeleton& sk, const motion* m, float time, pose& out)
    {
        out.global.resize(sk.bones.size());
        out.skin.resize(sk.bones.size());

        std::uint32_t frame = 0, next = 0;
        float         f = 0.0f;
        if (m) {
            const float t = std::clamp(time, 0.0f, m->duration()) * k_sample_fps;
            frame = std::min(static_cast<std::uint32_t>(t), m->frame_count - 1);
            next = std::min(frame + 1, m->frame_count - 1);
            f = std::clamp(t - static_cast<float>(frame), 0.0f, 1.0f);
        }

        for (int i : sk.order) {
            const bone& b = sk.bones[i];
            transform   local = b.bind_local;
            if (m) {
                const track& tr = m->tracks[i];

                const bool r_const = tr.rotations.size() == 1;
                const quat q = r_const ? tr.rotations[0] : detail::slerp(tr.rotations[frame], tr.rotations[next], f);

                math::vec3 p = tr.translations[0];
                if (tr.translations.size() > 1) {
                    p = tr.translations[frame] * (1.0f - f) + tr.translations[next] * f;
                }
                local = detail::from_quat(q, p);
            }
            out.global[i] = b.parent < 0 ? local : mul(out.global[b.parent], local);
            out.skin[i] = detail::to_tavros(mul(out.global[i], b.inverse_bind));
        }
    }

    // Position of a bone joint in Tavros model space
    inline math::vec3 joint_position(const pose& p, std::size_t bone_index) noexcept
    {
        return detail::swap_yz(p.global[bone_index].t);
    }

    // Wireframe of the bone shapes in the current pose. line(from, to) in Tavros model space
    template<class Line>
    void collision_lines(const skeleton& sk, const pose& p, Line&& line)
    {
        constexpr int   k_segments = 16;
        constexpr float k_two_pi = 6.28318530718f;

        if (p.global.size() != sk.bones.size()) {
            return;
        }

        for (std::size_t i = 0; i < sk.bones.size(); ++i) {
            const bone_shape& s = sk.bones[i].shape;
            const transform&  m = p.global[i];

            const auto edge = [&](const math::vec3& a, const math::vec3& b) {
                line(detail::swap_yz(m.point(a)), detail::swap_yz(m.point(b)));
            };
            const auto circle = [&](const math::vec3& c, const math::vec3& u, const math::vec3& v, float radius) {
                math::vec3 prev = c + u * radius;
                for (int k = 1; k <= k_segments; ++k) {
                    const float      a = k_two_pi * static_cast<float>(k) / k_segments;
                    const math::vec3 next = c + u * (std::cos(a) * radius) + v * (std::sin(a) * radius);
                    edge(prev, next);
                    prev = next;
                }
            };

            switch (s.type) {
            case bone_shape::kind::box: {
                const auto corner = [&](int c) {
                    return s.center + s.axis_x * ((c & 1) ? s.half_size.x : -s.half_size.x)
                         + s.axis_y * ((c & 2) ? s.half_size.y : -s.half_size.y)
                         + s.axis_z * ((c & 4) ? s.half_size.z : -s.half_size.z);
                };
                // An edge connects the corners that differ in one bit
                for (int c = 0; c < 8; ++c) {
                    for (int bit = 1; bit <= 4; bit <<= 1) {
                        if (!(c & bit)) {
                            edge(corner(c), corner(c | bit));
                        }
                    }
                }
                break;
            }
            case bone_shape::kind::sphere: {
                const math::vec3 x(1.0f, 0.0f, 0.0f), y(0.0f, 1.0f, 0.0f), z(0.0f, 0.0f, 1.0f);
                circle(s.center, x, y, s.radius);
                circle(s.center, y, z, s.radius);
                circle(s.center, z, x, s.radius);
                break;
            }
            case bone_shape::kind::cylinder: {
                const math::vec3 d = detail::normalized(s.axis_x);
                const math::vec3 helper = std::abs(d.x) < 0.9f ? math::vec3(1.0f, 0.0f, 0.0f) : math::vec3(0.0f, 1.0f, 0.0f);
                const math::vec3 u = detail::normalized(detail::cross(d, helper));
                const math::vec3 v = detail::cross(d, u);
                const math::vec3 top = s.center + d * (s.height * 0.5f);
                const math::vec3 bottom = s.center - d * (s.height * 0.5f);
                circle(top, u, v, s.radius);
                circle(bottom, u, v, s.radius);
                for (const math::vec3& side : {u, v, u * -1.0f, v * -1.0f}) {
                    edge(top + side * s.radius, bottom + side * s.radius);
                }
                break;
            }
            default:
                break;
            }
        }
    }

    // CPU skinning. `out` gets the same vertex count and order as src.vertices
    inline void skin(const mesh& src, const pose& p, std::vector<vertex>& out)
    {
        if (src.skin.size() != src.vertices.size()) {
            out = src.vertices; // rigid mesh
            return;
        }
        out.resize(src.vertices.size());
        for (std::size_t i = 0; i < src.vertices.size(); ++i) {
            const vertex&      v = src.vertices[i];
            const skin_vertex& s = src.skin[i];

            math::vec3 position(0.0f, 0.0f, 0.0f);
            math::vec3 normal(0.0f, 0.0f, 0.0f);
            for (int k = 0; k < 4; ++k) {
                const float w = s.weights[k];
                if (w == 0.0f || s.bones[k] >= p.skin.size()) {
                    continue;
                }
                const transform& m = p.skin[s.bones[k]];
                position = position + m.point(v.position) * w;
                normal = normal + m.vector(v.normal) * w;
            }

            const float len = std::sqrt(detail::dot(normal, normal));
            out[i] = {position, len > 1e-6f ? normal * (1.0f / len) : v.normal};
        }
    }
} // namespace tavros::sandbox::ogf
