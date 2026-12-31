#pragma once

#include "ogf_library.hpp"
#include "ogf_loader.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Loader of a compiled S.T.A.L.K.E.R. Call of Pripyat level: the files "level", "level.geom" and
// "level.cform". Format reference: OpenXRay (r2_loader.cpp, FVisual.cpp, FTreeVisual.cpp).
// Everything is converted to Tavros space (Z up). Only the most detailed LOD is taken.
namespace tavros::sandbox::level
{
    using ogf::file_data;
    using ogf::detail::bytes;

    struct vertex
    {
        math::vec3 position;
        math::vec3 normal;
    };

    enum class visual_type : std::uint8_t
    {
        normal = 0,
        hierarchy = 1,
        progressive = 2,
        lod = 6,
        tree_st = 7,
        tree_pm = 11,
    };

    /// One piece of geometry: a visual of the level, or the collision triangles of one material
    struct mesh
    {
        std::vector<vertex>        vertices;
        std::vector<std::uint32_t> indices; // triangle list, counter-clockwise front faces
        std::uint32_t              id = 0;  // visual index in the level, or the material of the collision
        visual_type                type = visual_type::normal;
        std::string                shader;
        std::string                texture; // may be a list: "a,b,c"
        math::vec3                 min = math::vec3(0.0f);
        math::vec3                 max = math::vec3(0.0f);

        std::size_t triangle_count() const noexcept
        {
            return indices.size() / 3;
        }
    };

    struct level_data
    {
        std::vector<mesh>                     meshes;    // visuals that have geometry
        std::vector<std::vector<std::size_t>> sectors;   // indices in `meshes`
        std::vector<mesh>                     collision; // one mesh per material
        std::uint16_t                         version = 0;
        std::size_t                           visual_count = 0;
        std::size_t                           skipped = 0; // visuals that could not be read
    };

    namespace detail
    {
        enum level_chunk : std::uint32_t
        {
            chunk_header = 1,
            chunk_shaders = 2,
            chunk_visuals = 3,
            chunk_sectors = 8,
            chunk_vb = 9,
            chunk_ib = 10,
            chunk_swis = 11,
        };

        // Visits the sub-chunks one after another, f(id, payload)
        template<class F>
        void for_each_chunk(bytes data, F&& f)
        {
            std::size_t   pos = 0;
            std::uint32_t id = 0, size = 0;
            while (data.read(pos, id) && data.read(pos + 4, size)) {
                pos += 8;
                if (size > data.size - pos) {
                    return;
                }
                if (!(id & ogf::detail::k_compress_mark)) {
                    f(id, bytes{data.data + pos, size});
                }
                pos += size;
            }
        }

        inline bool find(bytes data, std::uint32_t id, bytes& out) noexcept
        {
            return ogf::detail::find_chunk(data, id, out);
        }

        inline std::string read_string(bytes data, std::size_t& pos)
        {
            std::string s;
            while (pos < data.size && data.data[pos] != 0) {
                s.push_back(static_cast<char>(data.data[pos++]));
            }
            ++pos;
            return s;
        }

        // D3DVERTEXELEMENT9
        struct element
        {
            std::uint16_t stream;
            std::uint16_t offset;
            std::uint8_t  type;
            std::uint8_t  method;
            std::uint8_t  usage;
            std::uint8_t  usage_index;
        };

        enum : std::uint8_t
        {
            type_float1 = 0,
            type_float2 = 1,
            type_float3 = 2,
            type_float4 = 3,
            type_d3dcolor = 4,
            type_ubyte4 = 5,
            type_short2 = 6,
            type_short4 = 7,
            type_ubyte4n = 8,
            type_short2n = 9,
            type_short4n = 10,
            type_float16_2 = 15,
            type_float16_4 = 16,
            usage_position = 0,
            usage_normal = 3,
        };

        inline std::size_t type_size(std::uint8_t type) noexcept
        {
            switch (type) {
            case type_float1:
            case type_d3dcolor:
            case type_ubyte4:
            case type_short2:
            case type_ubyte4n:
            case type_short2n:
            case type_float16_2:
                return 4;
            case type_float2:
            case type_short4:
            case type_short4n:
            case type_float16_4:
                return 8;
            case type_float3:
                return 12;
            case type_float4:
                return 16;
            default:
                return 0;
            }
        }

        struct vertex_buffer
        {
            bytes        data;
            std::size_t  stride = 0;
            std::size_t  count = 0;
            std::size_t  position = 0;
            std::size_t  normal = 0;
            std::uint8_t normal_type = 0;
            bool         has_position = false;
            bool         has_normal = false;
        };

        struct index_buffer
        {
            bytes       data;
            std::size_t count = 0;
        };

        struct window
        {
            std::uint32_t offset = 0;
            std::uint16_t triangles = 0;
        };

        struct geometry
        {
            std::vector<vertex_buffer> vb;
            std::vector<index_buffer>  ib;
            std::vector<window>        swi; // the most detailed window of every item
        };

        inline const char* read_geometry(bytes file, geometry& out)
        {
            bytes vbs, ibs, swis;
            if (!find(file, chunk_vb, vbs) || !find(file, chunk_ib, ibs)) {
                return "level.geom: no vertex or index buffers";
            }

            std::uint32_t count = 0;
            std::size_t   pos = 4;
            vbs.read(0, count);
            for (std::uint32_t i = 0; i < count; ++i) {
                vertex_buffer vb;
                for (int n = 0;; ++n) {
                    element e{};
                    if (n > 64 || !vbs.read(pos, e)) {
                        return "level.geom: bad vertex declaration";
                    }
                    pos += sizeof(element);
                    if (e.stream == 0xFF) {
                        break;
                    }
                    vb.stride = std::max(vb.stride, static_cast<std::size_t>(e.offset) + type_size(e.type));
                    if (e.usage == usage_position && e.usage_index == 0 && (e.type == type_float3 || e.type == type_float4)) {
                        vb.position = e.offset;
                        vb.has_position = true;
                    }
                    if (e.usage == usage_normal && e.usage_index == 0 && (e.type == type_float3 || e.type == type_d3dcolor)) {
                        vb.normal = e.offset;
                        vb.normal_type = e.type;
                        vb.has_normal = true;
                    }
                }
                std::uint32_t vertices = 0;
                if (!vbs.read(pos, vertices)) {
                    return "level.geom: truncated vertex buffer";
                }
                pos += 4;
                if (vb.stride == 0 || vertices > (vbs.size - pos) / vb.stride) {
                    return "level.geom: truncated vertex buffer";
                }
                vb.count = vertices;
                vb.data = {vbs.data + pos, vertices * vb.stride};
                pos += vb.data.size;
                out.vb.push_back(vb);
            }

            pos = 4;
            ibs.read(0, count);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::uint32_t indices = 0;
                if (!ibs.read(pos, indices) || indices > (ibs.size - pos - 4) / 2) {
                    return "level.geom: truncated index buffer";
                }
                pos += 4;
                out.ib.push_back({{ibs.data + pos, indices * std::size_t(2)}, indices});
                pos += indices * std::size_t(2);
            }

            // Sliding windows, used by the trees
            if (find(file, chunk_swis, swis)) {
                pos = 4;
                swis.read(0, count);
                for (std::uint32_t i = 0; i < count; ++i) {
                    std::uint32_t windows = 0;
                    window        first;
                    if (!swis.read(pos + 16, windows)) {
                        return "level.geom: truncated sliding windows";
                    }
                    pos += 20;
                    if (windows > (swis.size - pos) / 8) {
                        return "level.geom: truncated sliding windows";
                    }
                    if (windows > 0) {
                        swis.read(pos, first.offset);
                        swis.read(pos + 4, first.triangles);
                    }
                    pos += windows * std::size_t(8);
                    out.swi.push_back(first);
                }
            }
            return nullptr;
        }

        inline math::vec3 sub(const math::vec3& a, const math::vec3& b) noexcept
        {
            return a - b;
        }

        inline math::vec3 normalized(const math::vec3& v) noexcept
        {
            const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            return len > 1e-8f ? v * (1.0f / len) : math::vec3(0.0f, 0.0f, 1.0f);
        }

        inline void compute_bounds(mesh& m) noexcept
        {
            if (m.vertices.empty()) {
                return;
            }
            m.min = m.max = m.vertices.front().position;
            for (const auto& v : m.vertices) {
                const auto& p = v.position;
                m.min = math::vec3(std::min(m.min.x, p.x), std::min(m.min.y, p.y), std::min(m.min.z, p.z));
                m.max = math::vec3(std::max(m.max.x, p.x), std::max(m.max.y, p.y), std::max(m.max.z, p.z));
            }
        }

        // Geometry of a visual that refers to the shared buffers of level.geom
        inline bool read_mesh(bytes visual, const geometry& geom, mesh& out)
        {
            bytes link;
            if (!find(visual, ogf::detail::chunk_gcontainer, link)) {
                return false;
            }
            std::uint32_t vb_id = 0, v_base = 0, v_count = 0, ib_id = 0, i_base = 0, i_count = 0;
            if (!link.read(0, vb_id) || !link.read(4, v_base) || !link.read(8, v_count)
                || !link.read(12, ib_id) || !link.read(16, i_base) || !link.read(20, i_count)) {
                return false;
            }
            if (vb_id >= geom.vb.size() || ib_id >= geom.ib.size()) {
                return false;
            }
            const vertex_buffer& vb = geom.vb[vb_id];
            const index_buffer&  ib = geom.ib[ib_id];

            // Progressive meshes: take the most detailed window
            if (out.type == visual_type::progressive) {
                bytes         swi;
                std::uint32_t offset = 0;
                std::uint16_t triangles = 0;
                if (!find(visual, ogf::detail::chunk_swidata, swi) || !swi.read(20, offset) || !swi.read(24, triangles)) {
                    return false;
                }
                i_base += offset;
                i_count = triangles * 3u;
            } else if (out.type == visual_type::tree_pm) {
                bytes         swi;
                std::uint32_t id = 0;
                if (!find(visual, ogf::detail::chunk_swicontainer, swi) || !swi.read(0, id) || id >= geom.swi.size()) {
                    return false;
                }
                i_base += geom.swi[id].offset;
                i_count = geom.swi[id].triangles * 3u;
            }

            if (!vb.has_position || v_base > vb.count || v_count > vb.count - v_base || i_base > ib.count || i_count > ib.count - i_base) {
                return false;
            }

            // Trees are stored in their own space and placed by a matrix: rows i, j, k, c
            float      xform[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            const bool tree = out.type == visual_type::tree_st || out.type == visual_type::tree_pm;
            if (tree) {
                bytes def;
                if (!find(visual, ogf::detail::chunk_treedef2, def) || !def.read(0, xform)) {
                    return false;
                }
            }
            const auto apply = [&](const float (&v)[3], float (&r)[3], float w) {
                for (int a = 0; a < 3; ++a) {
                    r[a] = v[0] * xform[a] + v[1] * xform[4 + a] + v[2] * xform[8 + a] + w * xform[12 + a];
                }
            };

            out.vertices.resize(v_count);
            for (std::uint32_t i = 0; i < v_count; ++i) {
                const std::size_t base = (static_cast<std::size_t>(v_base) + i) * vb.stride;
                float             p[3] = {}, n[3] = {0.0f, 1.0f, 0.0f}, wp[3], wn[3];
                vb.data.read(base + vb.position, p);
                if (vb.has_normal && vb.normal_type == type_float3) {
                    vb.data.read(base + vb.normal, n);
                } else if (vb.has_normal) {
                    // D3DCOLOR is b, g, r, a in memory, the normal is (r, g, b) * 2 - 1
                    std::uint8_t c[4] = {};
                    vb.data.read(base + vb.normal, c);
                    for (int a = 0; a < 3; ++a) {
                        n[a] = static_cast<float>(c[2 - a]) / 255.0f * 2.0f - 1.0f;
                    }
                }
                apply(p, wp, 1.0f);
                apply(n, wn, 0.0f);
                out.vertices[i] = {ogf::detail::to_tavros(wp), normalized(ogf::detail::to_tavros(wn))};
            }

            out.indices.reserve(i_count);
            for (std::uint32_t i = 0; i + 2 < i_count; i += 3) {
                std::uint16_t t[3] = {};
                ib.data.read((static_cast<std::size_t>(i_base) + i) * 2, t);
                if (t[0] >= v_count || t[1] >= v_count || t[2] >= v_count) {
                    return false;
                }
                // Swapping Y and Z mirrors the mesh, so the winding is flipped back
                out.indices.insert(out.indices.end(), {t[0], t[2], t[1]});
            }
            compute_bounds(out);
            return true;
        }

        // level.cform: u32 version, vertex count, face count, aabb; vertices; 16 byte triangles
        inline const char* read_collision(bytes file, std::vector<mesh>& out)
        {
            std::uint32_t version = 0, vertex_count = 0, face_count = 0;
            if (!file.read(0, version) || !file.read(4, vertex_count) || !file.read(8, face_count)) {
                return "level.cform: truncated header";
            }
            constexpr std::size_t k_header = 12 + 24;
            if (file.size < k_header || vertex_count > (file.size - k_header) / 12
                || face_count > (file.size - k_header - vertex_count * std::size_t(12)) / 16) {
                return "level.cform: truncated";
            }
            const std::size_t faces = k_header + vertex_count * std::size_t(12);

            std::map<std::uint32_t, mesh> materials;
            for (std::uint32_t f = 0; f < face_count; ++f) {
                std::uint32_t t[4] = {};
                file.read(faces + f * std::size_t(16), t);
                if (t[0] >= vertex_count || t[1] >= vertex_count || t[2] >= vertex_count) {
                    return "level.cform: index is out of range";
                }
                math::vec3 p[3];
                for (int k = 0; k < 3; ++k) {
                    float v[3] = {};
                    file.read(k_header + t[k] * std::size_t(12), v);
                    p[k] = ogf::detail::to_tavros(v);
                }
                std::swap(p[1], p[2]);
                const math::vec3 n = normalized(cross(sub(p[1], p[0]), sub(p[2], p[0])));

                const std::uint32_t material = t[3] & 0x3FFFu;
                mesh&               m = materials[material];
                m.id = material;
                for (int k = 0; k < 3; ++k) {
                    m.indices.push_back(static_cast<std::uint32_t>(m.vertices.size()));
                    m.vertices.push_back({p[k], n});
                }
            }
            for (auto& [id, m] : materials) {
                compute_bounds(m);
                out.push_back(std::move(m));
            }
            return nullptr;
        }
    } // namespace detail

    /**
     * @brief Loads the level from its folder.
     * @return nullptr on success, otherwise a description of the error.
     */
    inline const char* load(const std::filesystem::path& folder, level_data& out)
    {
        out = {};

        const file_data level_file = ogf::read_file(folder / "level");
        const file_data geom_file = ogf::read_file(folder / "level.geom");
        if (level_file.empty() || geom_file.empty()) {
            return "no 'level' or 'level.geom' file in the folder";
        }
        const auto as_bytes = [](const file_data& f) {
            return bytes{reinterpret_cast<const std::uint8_t*>(f.data()), f.size()};
        };
        const bytes file = as_bytes(level_file);

        detail::geometry geom;
        if (const char* error = detail::read_geometry(as_bytes(geom_file), geom)) {
            return error;
        }

        bytes header, shaders, visuals, sectors;
        if (detail::find(file, detail::chunk_header, header)) {
            header.read(0, out.version);
        }
        if (!detail::find(file, detail::chunk_shaders, shaders) || !detail::find(file, detail::chunk_visuals, visuals)) {
            return "level: no shaders or visuals (compressed chunks are not supported)";
        }

        // "shader/texture" strings, the visuals refer to them by index
        std::vector<std::pair<std::string, std::string>> table;
        std::uint32_t                                    shader_count = 0;
        shaders.read(0, shader_count);
        for (std::size_t pos = 4; table.size() < shader_count && pos < shaders.size;) {
            const std::string s = detail::read_string(shaders, pos);
            const auto        slash = s.find('/');
            table.emplace_back(s.substr(0, slash), slash == std::string::npos ? std::string() : s.substr(slash + 1));
        }

        std::vector<std::vector<std::uint32_t>> children;
        std::vector<int>                        visual_mesh; // visual -> index in out.meshes, -1
        detail::for_each_chunk(visuals, [&](std::uint32_t id, bytes visual) {
            children.emplace_back();
            visual_mesh.push_back(-1);

            bytes        h;
            std::uint8_t type = 0;
            if (!detail::find(visual, ogf::detail::chunk_header, h) || !h.read(1, type)) {
                ++out.skipped;
                return;
            }

            // Grouping visuals only refer to other visuals
            bytes links;
            if (detail::find(visual, ogf::detail::chunk_children_link, links)) {
                std::uint32_t count = 0, child = 0;
                links.read(0, count);
                for (std::uint32_t i = 0; i < count && links.read(4 + i * std::size_t(4), child); ++i) {
                    children.back().push_back(child);
                }
                return;
            }

            mesh m;
            m.id = id;
            m.type = static_cast<visual_type>(type);
            std::uint16_t shader_id = 0;
            h.read(2, shader_id);
            if (shader_id < table.size()) {
                m.shader = table[shader_id].first;
                m.texture = table[shader_id].second;
            }
            if (bytes tex; detail::find(visual, ogf::detail::chunk_texture, tex)) {
                std::size_t pos = 0;
                m.texture = detail::read_string(tex, pos);
                m.shader = detail::read_string(tex, pos);
            }
            if (!detail::read_mesh(visual, geom, m)) {
                ++out.skipped;
                return;
            }
            visual_mesh.back() = static_cast<int>(out.meshes.size());
            out.meshes.push_back(std::move(m));
        });
        out.visual_count = children.size();

        // A sector is a tree of visuals, its root is named in the sector chunk
        if (detail::find(file, detail::chunk_sectors, sectors)) {
            detail::for_each_chunk(sectors, [&](std::uint32_t, bytes sector) {
                bytes         root_chunk;
                std::uint32_t root = 0;
                if (!detail::find(sector, 2, root_chunk) || !root_chunk.read(0, root)) {
                    return;
                }
                auto&                      list = out.sectors.emplace_back();
                std::vector<std::uint32_t> stack{root};
                std::vector<bool>          seen(children.size(), false);
                while (!stack.empty()) {
                    const std::uint32_t v = stack.back();
                    stack.pop_back();
                    if (v >= children.size() || seen[v]) {
                        continue;
                    }
                    seen[v] = true;
                    if (visual_mesh[v] >= 0) {
                        list.push_back(static_cast<std::size_t>(visual_mesh[v]));
                    }
                    stack.insert(stack.end(), children[v].begin(), children[v].end());
                }
                std::sort(list.begin(), list.end());
            });
        }

        const file_data cform = ogf::read_file(folder / "level.cform");
        if (!cform.empty()) {
            if (const char* error = detail::read_collision(as_bytes(cform), out.collision)) {
                return error;
            }
        }
        return nullptr;
    }

    // ------------------------------------------------------------------ parts

    enum class grouping
    {
        texture,
        sector,
        type,
        collision,
    };

    /// A part of the level that can be drawn at once
    struct group
    {
        std::string              name;
        std::vector<const mesh*> meshes;
        std::size_t              triangles = 0;
    };

    inline const char* type_name(visual_type t) noexcept
    {
        switch (t) {
        case visual_type::normal:
            return "static";
        case visual_type::progressive:
            return "static progressive";
        case visual_type::tree_st:
            return "trees";
        case visual_type::tree_pm:
            return "trees progressive";
        default:
            return "other";
        }
    }

    /// The groups point into `data`
    inline std::vector<group> make_groups(const level_data& data, grouping by)
    {
        std::vector<group> groups;
        const auto         add = [](group& g, const mesh& m) {
            g.meshes.push_back(&m);
            g.triangles += m.triangle_count();
        };

        if (by == grouping::sector) {
            for (std::size_t i = 0; i < data.sectors.size(); ++i) {
                group g;
                g.name = "Sector " + std::to_string(i);
                for (const std::size_t m : data.sectors[i]) {
                    add(g, data.meshes[m]);
                }
                groups.push_back(std::move(g));
            }
        } else if (by == grouping::collision) {
            for (const auto& m : data.collision) {
                group g;
                g.name = "Material " + std::to_string(m.id);
                add(g, m);
                groups.push_back(std::move(g));
            }
        } else {
            std::map<std::string, group> named;
            for (const auto& m : data.meshes) {
                const std::string key = by == grouping::texture ? m.texture : type_name(m.type);
                group&            g = named[key];
                g.name = key.empty() ? "(no texture)" : key;
                add(g, m);
            }
            for (auto& [key, g] : named) {
                groups.push_back(std::move(g));
            }
        }
        return groups;
    }
} // namespace tavros::sandbox::level
