#pragma once

#include "ogf_animation.hpp"

#include <tavros/core/geometry/aabb3.hpp>

// Sandbox side: owns the model, plays motions and sequences, skins on the CPU
namespace tavros::sandbox::ogf
{
    class animated_model
    {
    public:
        bool  playing = true;
        bool  loop = true; // repeat the motion or the whole sequence
        float speed = 1.0f;

        load_options options; // applied by the next load_from_memory()

        static constexpr int   k_max_lod_levels = 8;
        static constexpr float k_root_motion_threshold = 0.02f; // meters, less means "stays in place"

        /**
         * @param read_omf  (const std::string& ref) -> range of file contents (a ref with "*" gives several)
         * @param warn      (const std::string& what, const char* error)
         * @return nullptr on success. If only the skeleton has failed, the static model is still usable
         */
        template<class ReadOmf, class Warn>
        const char* load_from_memory(const void* data, std::size_t size, ReadOmf&& read_omf, Warn&& warn)
        {
            m_model = {};
            m_skeleton = {};
            m_motions.clear();
            m_pose = {};
            m_skinned.clear();
            m_queue.clear();
            m_queue_pos = 0;
            m_current = -1;
            m_time = 0.0f;
            m_lod = 0;
            m_offset = math::vec3(0.0f);
            m_min = m_max = math::vec3(0.0f);

            if (const char* error = load(data, size, m_model, options)) {
                return error;
            }
            m_skinned.resize(m_model.meshes.size());

            if (const char* error = load_skeleton(data, size, m_skeleton, options.collision)) {
                refresh();
                return error;
            }

            if (options.animations) {
                // Motions inside the .ogf itself (most models have none)
                load_motions(data, size, m_skeleton, m_motions);

                // External .omf files
                for (const std::string& ref : motion_refs(data, size)) {
                    for (const auto& omf : read_omf(ref)) {
                        if (const char* error = load_motions(omf.data(), omf.size(), m_skeleton, m_motions)) {
                            warn(ref, error);
                        }
                    }
                }
            }

            refresh();
            return nullptr;
        }

        // ---------------------------------------------------------------- playback

        /// Plays one motion from the origin, -1 is the bind pose
        void select_motion(int index)
        {
            m_queue.clear();
            start(index);
        }

        /// Plays the motions one after another
        void play_sequence(std::vector<int> motions)
        {
            m_queue = std::move(motions);
            m_queue_pos = 0;
            start(m_queue.empty() ? -1 : m_queue.front());
            playing = true;
        }

        /// Returns -1 if there is no motion with this name (the names are lower case)
        int find_motion(std::string_view name) const noexcept
        {
            for (std::size_t i = 0; i < m_motions.size(); ++i) {
                if (m_motions[i].name == name) {
                    return static_cast<int>(i);
                }
            }
            return -1;
        }

        /// The next motion starts where the previous one has ended
        void set_root_motion(bool enabled)
        {
            m_root_motion = enabled;
            if (!enabled) {
                m_offset = math::vec3(0.0f);
                refresh();
            }
        }

        bool root_motion() const noexcept
        {
            return m_root_motion;
        }

        void update(float dt)
        {
            if (!playing || !current()) {
                return;
            }
            m_time += dt * speed * current()->speed;

            // The guard: empty motions must not hang the loop
            for (int guard = 0; guard < 16 && m_time >= current()->duration(); ++guard) {
                const float duration = current()->duration();
                const bool  in_queue = !m_queue.empty();
                const bool  last = in_queue && m_queue_pos + 1 >= m_queue.size();
                const bool  stop = !loop && (last || !in_queue);

                if (stop || (!in_queue && duration <= 0.0f)) {
                    m_time = duration;
                    break;
                }

                const float rest = m_time - duration;
                if (in_queue) {
                    m_queue_pos = (m_queue_pos + 1) % m_queue.size();
                }
                advance(in_queue ? m_queue[m_queue_pos] : m_current);
                m_time = rest;
            }
            refresh();
        }

        float time() const noexcept
        {
            return m_time;
        }

        int current_index() const noexcept
        {
            return m_current;
        }

        const motion* current() const noexcept
        {
            return m_current >= 0 ? &m_motions[m_current] : nullptr;
        }

        std::size_t sequence_size() const noexcept
        {
            return m_queue.size();
        }

        std::size_t sequence_position() const noexcept
        {
            return m_queue_pos;
        }

        const math::vec3& offset() const noexcept
        {
            return m_offset;
        }

        // ---------------------------------------------------------------- queries

        /// The box of the skinned vertices in the current pose
        geometry::aabb3 bounds() const noexcept
        {
            geometry::aabb3 box;
            box.min = m_min;
            box.max = m_max;
            return box;
        }

        float bone_weight(std::size_t mesh_index, std::size_t vertex_index, int bone_index) const noexcept
        {
            const auto& skin = m_model.meshes[mesh_index].skin;
            if (vertex_index >= skin.size() || bone_index < 0) {
                return 0.0f;
            }
            float weight = 0.0f;
            for (int k = 0; k < 4; ++k) {
                if (skin[vertex_index].bones[k] == bone_index) {
                    weight += skin[vertex_index].weights[k];
                }
            }
            return weight;
        }

        // Meshes have different numbers of windows, so the levels are spread evenly over them
        int lod_level_count() const noexcept
        {
            std::size_t count = 0;
            for (const auto& m : m_model.meshes) {
                count = std::max(count, m.lods.size());
            }
            return static_cast<int>(std::min<std::size_t>(count, k_max_lod_levels));
        }

        void set_lod(int level) noexcept
        {
            m_lod = std::clamp(level, 0, std::max(0, lod_level_count() - 1));
        }

        std::size_t triangle_count(int level) const noexcept
        {
            std::size_t count = 0;
            for (const auto& m : m_model.meshes) {
                count += m.indices(window_of(m, level)).size() / 3;
            }
            return count;
        }

        // Indices of the current level
        std::span<const std::uint16_t> indices(std::size_t mesh_index) const noexcept
        {
            const auto& m = m_model.meshes[mesh_index];
            return m.indices(window_of(m, m_lod));
        }

        const model& source() const noexcept
        {
            return m_model;
        }
        const skeleton& bones() const noexcept
        {
            return m_skeleton;
        }
        /// Empty global transforms if there is no skeleton. Includes the root motion offset
        const pose& current_pose() const noexcept
        {
            return m_pose;
        }
        const std::vector<motion>& motions() const noexcept
        {
            return m_motions;
        }
        const std::vector<vertex>& skinned_vertices(std::size_t mesh_index) const
        {
            return m_skinned[mesh_index];
        }

    private:
        std::size_t window_of(const mesh& m, int level) const noexcept
        {
            const int levels = lod_level_count();
            if (levels <= 1 || m.lods.empty()) {
                return 0;
            }
            return static_cast<std::size_t>(level) * (m.lods.size() - 1) / static_cast<std::size_t>(levels - 1);
        }

        void start(int index)
        {
            m_current = index >= 0 && index < static_cast<int>(m_motions.size()) ? index : -1;
            m_time = 0.0f;
            m_offset = math::vec3(0.0f);
            refresh();
        }

        // The bone that shows where the character is: the pelvis, otherwise the root
        std::size_t main_bone() const noexcept
        {
            for (std::size_t i = 0; i < m_skeleton.bones.size(); ++i) {
                if (m_skeleton.bones[i].name.find("pelvis") != std::string::npos) {
                    return i;
                }
            }
            return static_cast<std::size_t>(m_skeleton.order.front());
        }

        math::vec3 main_bone_position(const motion& m, float time) const
        {
            pose p;
            evaluate(m_skeleton, &m, time, p);
            return joint_position(p, main_bone());
        }

        void advance(int next)
        {
            if (!m_root_motion) {
                m_offset = math::vec3(0.0f);
            } else if (const motion* cur = current(); cur && next >= 0 && !m_skeleton.bones.empty()) {
                const math::vec3 begin = main_bone_position(*cur, 0.0f);
                const math::vec3 end = main_bone_position(*cur, cur->duration());
                const float      dx = end.x - begin.x, dy = end.y - begin.y; // Z is up
                if (dx * dx + dy * dy > k_root_motion_threshold * k_root_motion_threshold) {
                    const math::vec3 next_begin = main_bone_position(m_motions[next], 0.0f);
                    m_offset = m_offset + math::vec3(end.x - next_begin.x, end.y - next_begin.y, 0.0f);
                }
            }
            m_current = next;
        }

        void refresh()
        {
            if (!m_skeleton.bones.empty()) {
                evaluate(m_skeleton, current(), m_time, m_pose);
                const math::vec3 xray_offset = detail::swap_yz(m_offset);
                for (std::size_t i = 0; i < m_pose.global.size(); ++i) {
                    m_pose.global[i].t = m_pose.global[i].t + xray_offset;
                    m_pose.skin[i].t = m_pose.skin[i].t + m_offset;
                }
            }

            bool first = true;
            for (std::size_t i = 0; i < m_skinned.size(); ++i) {
                if (m_skeleton.bones.empty()) {
                    m_skinned[i] = m_model.meshes[i].vertices; // no skeleton: static model
                } else {
                    skin(m_model.meshes[i], m_pose, m_skinned[i]);
                }
                for (const auto& v : m_skinned[i]) {
                    const auto& p = v.position;
                    if (first) {
                        m_min = m_max = p;
                        first = false;
                        continue;
                    }
                    m_min = math::vec3(std::min(m_min.x, p.x), std::min(m_min.y, p.y), std::min(m_min.z, p.z));
                    m_max = math::vec3(std::max(m_max.x, p.x), std::max(m_max.y, p.y), std::max(m_max.z, p.z));
                }
            }
        }

        model                            m_model;
        skeleton                         m_skeleton;
        std::vector<motion>              m_motions;
        pose                             m_pose;
        std::vector<std::vector<vertex>> m_skinned;
        std::vector<int>                 m_queue;
        std::size_t                      m_queue_pos = 0;
        math::vec3                       m_offset = math::vec3(0.0f);
        math::vec3                       m_min = math::vec3(0.0f);
        math::vec3                       m_max = math::vec3(0.0f);
        int                              m_current = -1;
        float                            m_time = 0.0f;
        int                              m_lod = 0;
        bool                             m_root_motion = false;
    };
} // namespace tavros::sandbox::ogf
