#pragma once

#include <tavros/core/math.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

// Loader for S.T.A.L.K.E.R. (X-Ray) .ogf models: geometry and skin weights, no textures.
// Skinned vertices are stored in the bind pose, so they can be drawn without any bone transforms.
// Skeleton and animations are in ogf_animation.hpp
namespace tavros::sandbox::ogf
{
    struct vertex
    {
        math::vec3 position;
        math::vec3 normal;
    };

    struct skin_vertex
    {
        std::uint16_t bones[4] = {0, 0, 0, 0};
        float         weights[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    };

    // What to read from the file
    struct load_options
    {
        bool geometry = true;
        bool lods = true;       // every level of a progressive mesh, otherwise only the most detailed one
        bool collision = true;  // bone shapes of a skeletal model
        bool animations = true; // embedded and external motions
    };

    // A level of detail: a range of the index buffer
    struct lod_range
    {
        std::uint32_t first = 0;
        std::uint32_t count = 0;
    };

    struct mesh
    {
        std::vector<vertex>        vertices;
        std::vector<skin_vertex>   skin;           // parallel to vertices, empty for rigid meshes
        std::vector<std::uint16_t> index_buffer;   // triangle list of all levels, counter-clockwise front faces
        std::vector<lod_range>     lods;           // at least one, [0] is the most detailed
        std::string                texture;        // as written in the file, e.g. "act\\act_stalker"
        std::string                shader;         // e.g. "models\\model"
        std::uint32_t              vertex_format = 0;
        std::uint32_t              bone_links = 0; // bones per vertex, 0 for rigid meshes

        std::span<const std::uint16_t> indices(std::size_t lod = 0) const noexcept
        {
            if (lods.empty()) {
                return {};
            }
            const lod_range& r = lods[lod < lods.size() ? lod : lods.size() - 1];
            return {index_buffer.data() + r.first, r.count};
        }
    };

    struct model
    {
        std::vector<mesh> meshes;
        math::vec3        min = math::vec3(0.0f);
        math::vec3        max = math::vec3(0.0f);
    };

    namespace detail
    {
        enum chunk_id : std::uint32_t
        {
            chunk_header = 1,
            chunk_texture = 2,
            chunk_vertices = 3,
            chunk_indices = 4,
            chunk_swidata = 6,
            chunk_children = 9,
            chunk_children_link = 10,
            chunk_bone_names = 13,
            chunk_motions = 14,
            chunk_smparams = 15,
            chunk_ikdata = 16,
            chunk_userdata = 17,
            chunk_desc = 18,
            chunk_treedef2 = 12,
            chunk_swicontainer = 20,
            chunk_motion_refs = 19,
            chunk_gcontainer = 21,
            chunk_motion_refs2 = 24,
        };

        enum visual_type : std::uint8_t
        {
            type_normal = 0,
            type_hierarchy = 1,
            type_progressive = 2,
            type_skeleton_anim = 3,
            type_skeleton_geom_pm = 4,
            type_skeleton_geom_st = 5,
            type_skeleton_rigid = 10,
        };

        constexpr std::uint32_t k_compress_mark = 0x80000000u;
        constexpr std::uint8_t  k_format_version = 4;

        // Non-owning view of a byte range
        struct bytes
        {
            const std::uint8_t* data = nullptr;
            std::size_t         size = 0;

            template<class T>
            bool read(std::size_t offset, T& out) const noexcept
            {
                if (offset > size || size - offset < sizeof(T)) {
                    return false;
                }
                std::memcpy(&out, data + offset, sizeof(T)); // the file is not aligned
                return true;
            }
        };

        // A chunk is: u32 id, u32 size, payload
        inline bool find_chunk(bytes file, std::uint32_t id, bytes& out, bool* compressed = nullptr) noexcept
        {
            std::size_t   pos = 0;
            std::uint32_t cur_id = 0, cur_size = 0;
            while (file.read(pos, cur_id) && file.read(pos + 4, cur_size)) {
                pos += 8;
                if (cur_size > file.size - pos) {
                    return false;
                }
                if ((cur_id & ~k_compress_mark) == id) {
                    if (cur_id & k_compress_mark) {
                        if (compressed) {
                            *compressed = true;
                        }
                        return false;
                    }
                    out = {file.data + pos, cur_size};
                    return true;
                }
                pos += cur_size;
            }
            return false;
        }

        // X-Ray is left-handed with Y up, Tavros has Z up: swap Y and Z
        inline math::vec3 to_tavros(const float (&v)[3]) noexcept
        {
            return math::vec3(v[0], v[2], v[1]);
        }

        struct layout
        {
            std::size_t stride = 0;
            std::size_t position = 0;
            std::size_t normal = 0;
            std::size_t links = 0; // 0 for rigid meshes
        };

        // Skinned meshes: the format is the number of bone links (old and new encodings)
        inline bool skinned_layout(std::uint32_t format, layout& out) noexcept
        {
            constexpr std::uint32_t k_fvf = 0x12071980u;
            switch (format) {
            case 1:
            case 1 * k_fvf:
                out = {60, 0, 12, 1}; // P N T B uv u32_bone
                return true;
            case 2:
            case 2 * k_fvf:
                out = {64, 4, 16, 2}; // u16 bone[2] P N T B w uv
                return true;
            case 3:
            case 4 * k_fvf:           // sic: 3 links are encoded as 4 * k_fvf
                out = {70, 6, 18, 3}; // u16 bone[3] P N T B w[2] uv
                return true;
            case 4:
            case 5 * k_fvf:
                out = {76, 8, 20, 4}; // u16 bone[4] P N T B w[3] uv
                return true;
            default:
                return false;
            }
        }

        // Rigid meshes: the format is a Direct3D 9 FVF mask
        inline bool static_layout(std::uint32_t fvf, layout& out) noexcept
        {
            constexpr std::uint32_t k_xyz = 0x002, k_normal = 0x010, k_diffuse = 0x040, k_specular = 0x080;
            if ((fvf & 0x00E) != k_xyz) {
                return false;
            }
            std::size_t stride = 12;
            out.position = 0;
            out.normal = 0; // 0 means "no normal in the file"
            out.links = 0;
            if (fvf & k_normal) {
                out.normal = stride;
                stride += 12;
            }
            stride += (fvf & k_diffuse) ? 4 : 0;
            stride += (fvf & k_specular) ? 4 : 0;

            const std::uint32_t uv_count = (fvf >> 8) & 0xF;
            for (std::uint32_t i = 0; i < uv_count; ++i) {
                constexpr std::size_t k_sizes[4] = {8, 12, 16, 4}; // D3DFVF_TEXCOORDSIZEn
                stride += k_sizes[(fvf >> (16 + i * 2)) & 0x3];
            }
            out.stride = stride;
            return true;
        }

        // `base` is the offset of a vertex that is already known to be inside `vb`
        inline skin_vertex read_skin(bytes vb, std::size_t base, const layout& l) noexcept
        {
            skin_vertex s;
            if (l.links == 1) {
                std::uint32_t bone = 0;
                vb.read(base + 56, bone);
                s.bones[0] = static_cast<std::uint16_t>(bone);
                s.weights[0] = 1.0f;
                return s;
            }
            for (std::size_t i = 0; i < l.links; ++i) {
                vb.read(base + i * 2, s.bones[i]);
            }
            const std::size_t weights = l.links == 2 ? 52 : (l.links == 3 ? 54 : 56);
            if (l.links == 2) {
                float w = 0.0f; // weight of the second bone
                vb.read(base + weights, w);
                s.weights[0] = 1.0f - w;
                s.weights[1] = w;
                return s;
            }
            float rest = 1.0f;
            for (std::size_t i = 0; i + 1 < l.links; ++i) {
                vb.read(base + weights + i * 4, s.weights[i]);
                rest -= s.weights[i];
            }
            s.weights[l.links - 1] = rest;
            return s;
        }

        inline const char* load_mesh(bytes file, std::uint8_t type, model& out, const load_options& options)
        {
            const bool skinned = type == type_skeleton_geom_pm || type == type_skeleton_geom_st;
            const bool progressive = type == type_skeleton_geom_pm || type == type_progressive;

            bytes vb, ib, unused;
            bool  compressed = false;
            if (find_chunk(file, chunk_gcontainer, unused)) {
                return "geometry is stored in level buffers, not in the .ogf";
            }
            if (!find_chunk(file, chunk_vertices, vb, &compressed) || !find_chunk(file, chunk_indices, ib, &compressed)) {
                return compressed ? "compressed chunks are not supported" : "no vertex or index chunk";
            }

            std::uint32_t format = 0, vertex_count = 0, index_count = 0;
            if (!vb.read(0, format) || !vb.read(4, vertex_count) || !ib.read(0, index_count)) {
                return "truncated geometry header";
            }

            layout l;
            if (!(skinned ? skinned_layout(format, l) : static_layout(format, l))) {
                return "unknown vertex format";
            }
            if (vertex_count > (vb.size - 8) / l.stride || index_count > (ib.size - 4) / 2) {
                return "truncated geometry";
            }

            // Progressive meshes keep every LOD in one index buffer. Window 0 is the most detailed one
            std::vector<lod_range> lods;
            if (progressive) {
                bytes         swi;
                std::uint32_t window_count = 0;
                // 16 reserved bytes, u32 count, then {u32 offset, u16 tris, u16 verts}
                if (!find_chunk(file, chunk_swidata, swi) || !swi.read(16, window_count) || window_count == 0
                    || window_count > (swi.size - 20) / 8) {
                    return "bad sliding window data";
                }
                if (!options.lods) {
                    window_count = 1;
                }
                for (std::uint32_t w = 0; w < window_count; ++w) {
                    std::uint32_t offset = 0;
                    std::uint16_t tri_count = 0;
                    swi.read(20 + std::size_t(w) * 8, offset);
                    swi.read(24 + std::size_t(w) * 8, tri_count);
                    if (offset > index_count || tri_count * 3u > index_count - offset) {
                        return "sliding window is out of range";
                    }
                    if (offset % 3 != 0) {
                        return "sliding window is not aligned to triangles";
                    }
                    lods.push_back({offset, tri_count * 3u});
                }
            } else {
                lods.push_back({0, index_count - index_count % 3});
            }

            // Without LODs only the range of the single level is copied
            std::uint32_t begin = 0, end = index_count - index_count % 3;
            if (!options.lods) {
                begin = lods[0].first;
                end = begin + lods[0].count;
                lods[0].first = 0;
            }

            mesh m;
            m.vertex_format = format;
            m.bone_links = static_cast<std::uint32_t>(l.links);
            if (bytes tex; find_chunk(file, chunk_texture, tex)) {
                // Two zero terminated strings: texture and shader
                const char* p = reinterpret_cast<const char*>(tex.data);
                const char* end_of_chunk = p + tex.size;
                for (std::string* s : {&m.texture, &m.shader}) {
                    while (p < end_of_chunk && *p != '\0') {
                        s->push_back(*p++);
                    }
                    ++p;
                }
            }
            m.vertices.reserve(vertex_count);
            if (skinned) {
                m.skin.reserve(vertex_count);
            }
            for (std::uint32_t i = 0; i < vertex_count; ++i) {
                const std::size_t base = 8 + static_cast<std::size_t>(i) * l.stride;

                float p[3] = {}, n[3] = {0.0f, 1.0f, 0.0f};
                vb.read(base + l.position, p);
                if (skinned || l.normal != 0) {
                    vb.read(base + l.normal, n);
                }
                m.vertices.push_back({to_tavros(p), to_tavros(n)});
                if (skinned) {
                    m.skin.push_back(read_skin(vb, base, l));
                }
            }

            m.index_buffer.reserve(end - begin);
            for (std::uint32_t i = begin; i + 2 < end; i += 3) {
                std::uint16_t tri[3] = {};
                ib.read(4 + static_cast<std::size_t>(i) * 2, tri);
                if (tri[0] >= vertex_count || tri[1] >= vertex_count || tri[2] >= vertex_count) {
                    return "index is out of range";
                }
                // Swapping Y and Z mirrors the mesh, so the winding has to be flipped back
                m.index_buffer.push_back(tri[0]);
                m.index_buffer.push_back(tri[2]);
                m.index_buffer.push_back(tri[1]);
            }
            m.lods = std::move(lods);

            out.meshes.push_back(std::move(m));
            return nullptr;
        }

        inline const char* load_visual(bytes file, model& out, int depth, const load_options& options)
        {
            bytes header;
            if (!find_chunk(file, chunk_header, header)) {
                return "no header chunk, not an .ogf file";
            }
            std::uint8_t version = 0, type = 0;
            if (!header.read(0, version) || !header.read(1, type)) {
                return "truncated header";
            }
            if (version != k_format_version) {
                return "unsupported format version";
            }

            switch (type) {
            case type_normal:
            case type_progressive:
            case type_skeleton_geom_pm:
            case type_skeleton_geom_st:
                return load_mesh(file, type, out, options);

            case type_hierarchy:
            case type_skeleton_anim:
            case type_skeleton_rigid: {
                bytes children, child;
                bool  compressed = false;
                if (depth > 8) {
                    return "hierarchy is too deep";
                }
                if (!find_chunk(file, chunk_children, children, &compressed)) {
                    if (find_chunk(file, chunk_children_link, child)) {
                        return "children are links to level visuals";
                    }
                    return compressed ? "compressed chunks are not supported" : "no children chunk";
                }
                // The children are sub-chunks with ids 0, 1, 2, ..., each one is a whole .ogf
                for (std::uint32_t i = 0; find_chunk(children, i, child); ++i) {
                    if (const char* error = load_visual(child, out, depth + 1, options)) {
                        return error;
                    }
                }
                return nullptr;
            }

            default:
                return "unsupported visual type (LOD, tree or particles)";
            }
        }
    } // namespace detail

    /**
     * @brief Parses the contents of an .ogf file.
     * @return nullptr on success, otherwise a description of the error (`out` is left empty).
     */
    inline const char* load(const void* data, std::size_t size, model& out, const load_options& options = {})
    {
        out = {};
        if (!data || size == 0) {
            return "file is empty or missing";
        }

        if (!options.geometry) {
            return nullptr;
        }

        const char* error = detail::load_visual({static_cast<const std::uint8_t*>(data), size}, out, 0, options);
        if (!error && out.meshes.empty()) {
            error = "model has no geometry";
        }
        if (error) {
            out = {};
            return error;
        }

        bool first = true;
        for (const auto& m : out.meshes) {
            for (const auto& v : m.vertices) {
                const auto& p = v.position;
                if (first) {
                    out.min = out.max = p;
                    first = false;
                    continue;
                }
                out.min = math::vec3(p.x < out.min.x ? p.x : out.min.x, p.y < out.min.y ? p.y : out.min.y, p.z < out.min.z ? p.z : out.min.z);
                out.max = math::vec3(p.x > out.max.x ? p.x : out.max.x, p.y > out.max.y ? p.y : out.max.y, p.z > out.max.z ? p.z : out.max.z);
            }
        }
        return nullptr;
    }

    namespace detail
    {
        inline const char* chunk_name(std::uint32_t id) noexcept
        {
            constexpr const char* k_names[] = {
                "?", "header", "texture", "vertices", "indices", "p_map", "swidata", "vcontainer",
                "icontainer", "children", "children_links", "lod_def", "tree_def", "bone_names", "motions",
                "motion_params", "ik_data", "userdata", "description", "motion_refs", "swi_container",
                "gcontainer", "fast_path", "lods", "motion_refs2"
            };
            return id < sizeof(k_names) / sizeof(k_names[0]) ? k_names[id] : "?";
        }

        // `children` - the chunk ids are child numbers, every child is a whole .ogf
        template<class Print>
        void dump(bytes file, int depth, bool children, Print& print)
        {
            std::size_t   pos = 0;
            std::uint32_t id = 0, size = 0;
            while (depth < 8 && file.read(pos, id) && file.read(pos + 4, size)) {
                pos += 8;
                if (size > file.size - pos) {
                    break;
                }
                const std::uint32_t clean = id & ~k_compress_mark;
                std::string         line(static_cast<std::size_t>(depth) * 2, ' ');
                line += children ? "child " : "chunk ";
                line += std::to_string(clean);
                if (!children) {
                    line += std::string(" ") + chunk_name(clean);
                }
                line += ", " + std::to_string(size) + " bytes";
                if (id & k_compress_mark) {
                    line += " (compressed)";
                }
                print(line);

                const bytes payload{file.data + pos, size};
                if (children) {
                    dump(payload, depth + 1, false, print);
                } else if (clean == chunk_children) {
                    dump(payload, depth + 1, true, print);
                }
                pos += size;
            }
        }
    } // namespace detail

    /// Prints the chunk tree of an .ogf / .omf file, print(const std::string&)
    template<class Print>
    void dump_chunks(const void* data, std::size_t size, Print&& print)
    {
        if (data) {
            detail::dump({static_cast<const std::uint8_t*>(data), size}, 0, false, print);
        }
    }

    /// Text of the userdata chunk (an ini config of the model), empty if there is none
    inline std::string read_userdata(const void* data, std::size_t size)
    {
        detail::bytes chunk;
        if (!data || !detail::find_chunk({static_cast<const std::uint8_t*>(data), size}, detail::chunk_userdata, chunk)) {
            return {};
        }
        std::string text(reinterpret_cast<const char*>(chunk.data), chunk.size);
        return text.substr(0, text.find('\0'));
    }
} // namespace tavros::sandbox::ogf
