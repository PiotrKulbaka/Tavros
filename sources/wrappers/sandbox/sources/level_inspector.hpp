#pragma once

#include "level_loader.hpp"

#include <tavros/core/logger/logger.hpp>
#include <tavros/renderer/renderer/debug_renderer.hpp>
#include <tavros/ui/all.hpp>

#include <functional>

// The level section of the menu: choosing a level and a part of it, drawing that part
namespace tavros::sandbox::level
{
    class inspector
    {
    public:
        using focus_handler = std::function<void(const math::vec3& center, float radius)>;

        static constexpr std::size_t k_max_triangles = 3'500'000; // per frame, raise if the renderer allows
        static constexpr int         k_max_list_items = 400;      // every item of a dropdown is a widget

        /// Adds the widgets to the menu. The inspector must outlive the menu
        void attach(ui::widget& menu, focus_handler focus)
        {
            m_focus = std::move(focus);

            m_separator.set_thickness(1.0f);
            m_separator.set_spacing(10.0f);
            m_title.set_text("Level (Call of Pripyat)");

            m_folder.set_columns(40);
            m_folder.set_text("C:/Users/Piotr/Desktop/assets/levels");
            m_folder.set_horizontal_alignment(ui::alignment::stretch);
            m_filter.set_columns(40);
            m_filter_title.set_text("Part filter:");
            m_filter.set_horizontal_alignment(ui::alignment::stretch);

            m_scan.label().set_text("Find levels");
            m_scan.set_on_click([this](ui::button&) { scan(); });
            m_prev.label().set_text("Previous mesh");
            m_prev.set_on_click([this](ui::button&) { step_mesh(-1); });
            m_next.label().set_text("Next mesh");
            m_next.set_on_click([this](ui::button&) { step_mesh(1); });
            m_focus_button.label().set_text("Focus part");
            m_focus_button.set_on_click([this](ui::button&) { focus_part(); });

            m_show.set_text("Show level");
            m_show.set_checked(true);

            m_levels.set_placeholder("Level");
            m_levels.set_on_selected([this](ui::dropdown&, int32 i) {
                if (i >= 0 && !m_syncing) {
                    load_level(static_cast<std::size_t>(i));
                }
            });

            m_grouping.set_placeholder("Group by");
            m_grouping.set_on_selected([this](ui::dropdown&, int32 i) {
                if (i >= 0 && !m_syncing) {
                    regroup(static_cast<grouping>(i));
                }
            });
            m_syncing = true;
            m_grouping.add_items({"Parts by texture", "Parts by sector", "Parts by type", "Collision by material"});
            m_grouping.set_selected_index(0);
            m_syncing = false;

            m_parts.set_placeholder("Part");
            m_parts.set_on_selected([this](ui::dropdown&, int32 i) {
                if (i >= 0 && !m_syncing) {
                    m_group = m_group_map[static_cast<std::size_t>(i)];
                    m_mesh = -1;
                    update_info();
                    focus_part();
                }
            });

            menu.add_child(&m_separator);
            menu.add_child(&m_title, &m_folder, &m_scan, &m_levels, &m_show, &m_grouping);
            menu.add_child(&m_filter_title, &m_filter, &m_parts, &m_prev, &m_next, &m_focus_button);
            menu.add_child(&m_info_part, &m_info_mesh, &m_info_texture, &m_info_status);
        }

        /// Call every frame
        void update()
        {
            const auto filter = ogf::to_lower(ogf::trim(std::string_view(m_filter.text())));
            if (filter != m_filter_text) {
                m_filter_text = filter;
                fill_parts();
            }
        }

        /// Draws the selected part, returns the number of triangles
        std::size_t draw(renderer::debug_renderer& d)
        {
            if (!m_show.is_checked() || m_group < 0) {
                return 0;
            }
            d.set_depth_test(renderer::debug_depth_test_mode::depth_write);

            std::size_t  count = 0;
            const group& g = m_groups[static_cast<std::size_t>(m_group)];
            for (std::size_t i = 0; i < g.meshes.size() && count < k_max_triangles; ++i) {
                if (m_mesh >= 0 && static_cast<int>(i) != m_mesh) {
                    continue;
                }
                const mesh& m = *g.meshes[i];
                const auto  color = color_of(m.texture.empty() ? std::to_string(m.id) : m.texture);
                for (std::size_t k = 0; k + 2 < m.indices.size() && count < k_max_triangles; k += 3, ++count) {
                    const auto& a = m.vertices[m.indices[k]];
                    const auto& b = m.vertices[m.indices[k + 1]];
                    const auto& c = m.vertices[m.indices[k + 2]];
                    d.triangle(a.position, a.normal, b.position, b.normal, c.position, c.normal, color);
                }
            }
            d.set_depth_test(renderer::debug_depth_test_mode::depth_test);
            return count;
        }

    private:
        // Muted colors, the same texture always gets the same one
        static math::color32 color_of(const std::string& key) noexcept
        {
            std::uint32_t h = 2166136261u;
            for (const char c : key) {
                h = (h ^ static_cast<std::uint8_t>(c)) * 16777619u;
            }
            return math::color32(
                static_cast<std::uint8_t>(120 + (h & 0x5F)),
                static_cast<std::uint8_t>(120 + ((h >> 8) & 0x5F)),
                static_cast<std::uint8_t>(120 + ((h >> 16) & 0x5F)), 255
            );
        }

        // The folder is either one level or a folder with levels
        void scan()
        {
            namespace fs = std::filesystem;
            const auto      root = ogf::to_path(ogf::trim(std::string_view(m_folder.text())));
            std::error_code ec;

            m_level_folders.clear();
            std::vector<std::string> names;
            if (fs::is_regular_file(root / "level", ec)) {
                m_level_folders.push_back(root);
            } else {
                fs::directory_iterator it(root, ec);
                for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
                    std::error_code entry_error;
                    if (fs::is_regular_file(it->path() / "level", entry_error)) {
                        m_level_folders.push_back(it->path());
                    }
                }
                std::sort(m_level_folders.begin(), m_level_folders.end());
            }
            for (const auto& f : m_level_folders) {
                names.push_back(ogf::to_utf8(f.filename()));
            }

            m_syncing = true;
            m_levels.set_items(names);
            m_syncing = false;
            print(m_info_status, "Levels found: " + std::to_string(names.size()));
        }

        void load_level(std::size_t index)
        {
            m_groups.clear(); // they point into the old data
            m_group = -1;
            m_mesh = -1;

            const char* error = load(m_level_folders[index], m_data);
            if (error) {
                print(m_info_status, error);
                m_data = {};
            } else {
                print(m_info_status, "v" + std::to_string(m_data.version) + ": visuals " + std::to_string(m_data.visual_count) + ", meshes " + std::to_string(m_data.meshes.size()) + ", sectors " + std::to_string(m_data.sectors.size()) + ", skipped " + std::to_string(m_data.skipped));
            }
            regroup(m_by);
        }

        void regroup(grouping by)
        {
            m_by = by;
            m_group = -1;
            m_mesh = -1;
            m_groups = make_groups(m_data, by);
            fill_parts();
            update_info();
        }

        void fill_parts()
        {
            std::vector<std::string> names;
            m_group_map.clear();
            for (std::size_t i = 0; i < m_groups.size() && static_cast<int>(names.size()) < k_max_list_items; ++i) {
                const group& g = m_groups[i];
                if (m_filter_text.empty() || ogf::to_lower(g.name).find(m_filter_text) != std::string::npos) {
                    names.push_back(g.name + " (" + std::to_string(g.triangles) + ")");
                    m_group_map.push_back(static_cast<int>(i));
                }
            }
            m_syncing = true;
            m_parts.set_items(names);
            const auto it = std::find(m_group_map.begin(), m_group_map.end(), m_group);
            m_parts.set_selected_index(it == m_group_map.end() ? -1 : static_cast<int32>(it - m_group_map.begin()));
            m_syncing = false;
        }

        // -1 is the whole part
        void step_mesh(int step)
        {
            if (m_group < 0) {
                return;
            }
            const int count = static_cast<int>(m_groups[static_cast<std::size_t>(m_group)].meshes.size()) + 1;
            m_mesh = (m_mesh + 1 + step + count) % count - 1;
            update_info();
        }

        void focus_part()
        {
            if (m_group < 0 || !m_focus) {
                return;
            }
            const group& g = m_groups[static_cast<std::size_t>(m_group)];
            math::vec3   min(1e30f), max(-1e30f);
            for (std::size_t i = 0; i < g.meshes.size(); ++i) {
                if (m_mesh >= 0 && static_cast<int>(i) != m_mesh) {
                    continue;
                }
                const mesh& m = *g.meshes[i];
                min = math::vec3(std::min(min.x, m.min.x), std::min(min.y, m.min.y), std::min(min.z, m.min.z));
                max = math::vec3(std::max(max.x, m.max.x), std::max(max.y, m.max.y), std::max(max.z, m.max.z));
            }
            if (min.x > max.x) {
                return;
            }
            const math::vec3 half = (max - min) * 0.5f;
            m_focus((min + max) * 0.5f, std::sqrt(half.x * half.x + half.y * half.y + half.z * half.z));
        }

        void update_info()
        {
            if (m_group < 0) {
                print(m_info_part, "No part selected");
                print(m_info_mesh, "");
                print(m_info_texture, "");
                return;
            }
            const group& g = m_groups[static_cast<std::size_t>(m_group)];
            print(m_info_part, "Meshes: " + std::to_string(g.meshes.size()) + ", triangles: " + std::to_string(g.triangles) + (g.triangles > k_max_triangles ? " (cut)" : ""));
            if (m_mesh < 0) {
                print(m_info_mesh, "Mesh: all");
                print(m_info_texture, "");
                return;
            }
            const mesh& m = *g.meshes[static_cast<std::size_t>(m_mesh)];
            print(m_info_mesh, "Mesh " + std::to_string(m_mesh) + ", visual " + std::to_string(m.id) + ", " + type_name(m.type) + ", tris " + std::to_string(m.triangle_count()));
            print(m_info_texture, m.shader + " | " + m.texture);
        }

        static void print(ui::label& l, const std::string& text)
        {
            core::long_string s;
            s.fprint("{}", text);
            l.set_text(s);
        }

        level_data                         m_data;
        std::vector<group>                 m_groups;
        std::vector<int>                   m_group_map; // dropdown item -> m_groups
        std::vector<std::filesystem::path> m_level_folders;
        std::string                        m_filter_text;
        focus_handler                      m_focus;
        grouping                           m_by = grouping::texture;
        int                                m_group = -1;
        int                                m_mesh = -1;
        bool                               m_syncing = false;

        ui::separator  m_separator;
        ui::label      m_title, m_filter_title, m_info_part, m_info_mesh, m_info_texture, m_info_status;
        ui::text_field m_folder, m_filter;
        ui::button     m_scan, m_prev, m_next, m_focus_button;
        ui::checkbox   m_show;
        ui::dropdown   m_levels, m_grouping, m_parts;
    };
} // namespace tavros::sandbox::level
