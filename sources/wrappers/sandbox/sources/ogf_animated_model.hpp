#pragma once

#include "ogf_animation.hpp"

// Sandbox side: owns the model, plays motions, skins on the CPU
namespace tavros::sandbox::ogf
{
    class animated_model
    {
    public:
        bool  show_skeleton = false;
        bool  playing = true;
        bool  loop = true; // also loop motions that are marked as "stop at end"
        float speed = 1.0f;

        /**
         * @param read_omf  (const std::string& ref) -> file contents with data() and size_bytes(), empty if not found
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
            m_current = -1;
            m_time = 0.0f;

            if (const char* error = load(data, size, m_model)) {
                return error;
            }
            m_skinned.resize(m_model.meshes.size());

            if (const char* error = load_skeleton(data, size, m_skeleton)) {
                refresh();
                return error;
            }

            // Motions inside the .ogf itself (most models have none)
            load_motions(data, size, m_skeleton, m_motions);

            // External .omf files
            for (const std::string& ref : motion_refs(data, size)) {
                const auto omf = read_omf(ref);
                if (const char* error = load_motions(omf.data(), omf.size_bytes(), m_skeleton, m_motions)) {
                    warn(ref, error);
                }
            }

            refresh();
            return nullptr;
        }

        // -1 is the bind pose
        void select_motion(int index)
        {
            m_current = index >= 0 && index < static_cast<int>(m_motions.size()) ? index : -1;
            m_time = 0.0f;
            refresh();
        }

        void update(float dt)
        {
            const motion* m = current();
            if (!m || !playing) {
                return;
            }
            const float duration = m->duration();
            m_time += dt * speed * m->speed;
            if (duration <= 0.0f) {
                m_time = 0.0f;
            } else if (loop || !m->stop_at_end) {
                m_time = std::fmod(m_time, duration);
                if (m_time < 0.0f) {
                    m_time += duration;
                }
            } else {
                m_time = std::clamp(m_time, 0.0f, duration);
            }
            refresh();
        }

        // line(from, to) in model space
        template<class Line>
        void draw_skeleton(Line&& line) const
        {
            if (!show_skeleton || m_pose.global.size() != m_skeleton.bones.size()) {
                return;
            }
            for (std::size_t i = 0; i < m_skeleton.bones.size(); ++i) {
                const int parent = m_skeleton.bones[i].parent;
                if (parent >= 0) {
                    line(joint_position(m_pose, static_cast<std::size_t>(parent)), joint_position(m_pose, i));
                }
            }
        }

        const model& source() const noexcept
        {
            return m_model;
        }
        const std::vector<motion>& motions() const noexcept
        {
            return m_motions;
        }
        const std::vector<vertex>& skinned_vertices(std::size_t mesh_index) const
        {
            return m_skinned[mesh_index];
        }
        int current_index() const noexcept
        {
            return m_current;
        }

    private:
        const motion* current() const noexcept
        {
            return m_current >= 0 ? &m_motions[m_current] : nullptr;
        }

        void refresh()
        {
            if (!m_skeleton.bones.empty()) {
                evaluate(m_skeleton, current(), m_time, m_pose);
            }
            for (std::size_t i = 0; i < m_skinned.size(); ++i) {
                if (m_skeleton.bones.empty()) {
                    m_skinned[i] = m_model.meshes[i].vertices; // no skeleton: static model
                } else {
                    skin(m_model.meshes[i], m_pose, m_skinned[i]);
                }
            }
        }

        model                            m_model;
        skeleton                         m_skeleton;
        std::vector<motion>              m_motions;
        pose                             m_pose;
        std::vector<std::vector<vertex>> m_skinned;
        int                              m_current = -1;
        float                            m_time = 0.0f;
    };
} // namespace tavros::sandbox::ogf