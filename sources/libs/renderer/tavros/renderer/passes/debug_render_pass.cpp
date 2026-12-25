#include <tavros/renderer/passes/debug_render_pass.hpp>

#include <tavros/renderer/render_system.hpp>
#include <tavros/core/logger/logger.hpp>

#include <algorithm>

namespace tavros::renderer
{
    namespace
    {
        core::logger logger("debug_render_pass");

        constexpr uint32 k_debug_vertex_buffer_binding_index = 1;

        constexpr uint32 k_invalid_material = 0xFFFFFFFF;

        // Index = depth mode * 3 + topology (triangles, lines, points).
        // Depth mode order matches debug_depth_test_mode: none, depth_test, depth_write.
        constexpr const char* k_material_names[] = {
            "debug_materials.triangles_no_test",
            "debug_materials.lines_no_test",
            "debug_materials.points_no_test",

            "debug_materials.triangles_test",
            "debug_materials.lines_test",
            "debug_materials.points_test",

            "debug_materials.triangles_test_write",
            "debug_materials.lines_test_write",
            "debug_materials.points_test_write",
        };

        constexpr const char* k_skybox_material_name = "debug_materials.skybox";

        constexpr const char* k_grid_material_names[] = {
            "debug_materials.grid_no_test",
            "debug_materials.grid_test",
            "debug_materials.grid_test_write",
        };


        // 1 vertex - point, 2 - line, 3 - triangle. Returns 0xFFFFFFFF for an invalid count.
        uint32 topology_index(uint32 vertex_count) noexcept
        {
            switch (vertex_count) {
            case 3:
                return 0; // triangles
            case 2:
                return 1; // lines
            case 1:
                return 2; // points
            default:
                return 0xFFFFFFFF;
            }
        }

        uint32 depth_mode_index(renderer::debug_depth_test_mode m) noexcept
        {
            const auto v = static_cast<uint32>(m);
            return v < 3 ? v : 1; // unknown value - fallback to depth_test
        }

        uint32 material_index(const renderer::debug_draw_primitive_t& p) noexcept
        {
            return depth_mode_index(p.test) * 3 + topology_index(p.verts.size);
        }

        // Draw order: depth_write -> depth_test -> none (overlay last);
        // inside one mode: triangles -> lines -> points.
        uint32 sort_key(const renderer::debug_draw_primitive_t& p) noexcept
        {
            return (2 - depth_mode_index(p.test)) * 3 + topology_index(p.verts.size);
        }

        struct gpu_grid_t
        {
            math::mat4    transform;
            math::color32 minor_color;
            math::color32 major_color;
            math::color32 axis_u_color;
            math::color32 axis_v_color;
            float         minor_line_width;
            float         major_line_width;
            float         axis_line_width;
            float         minor_step;
            float         major_step;
        };
        static_assert(sizeof(gpu_grid_t) == 112);

    } // namespace

    debug_render_pass::debug_render_pass(render_system* rs)
        : m_rs(rs)
    {
        auto* rm = m_rs->resource_manager();

        material::vertex_attribute vert_attribs[] = {
            {"a_pos", sizeof(debug_vertex3d_t), offsetof(debug_vertex3d_t, pos), 0},
            {"a_norm", sizeof(debug_vertex3d_t), offsetof(debug_vertex3d_t, normal), 0},
            {"a_color", sizeof(debug_vertex3d_t), offsetof(debug_vertex3d_t, color), 0},
            {"a_uv", sizeof(debug_vertex3d_t), offsetof(debug_vertex3d_t, uv), 0},
        };

        rm->set_material_load_params(vert_attribs, 1, rhi::pixel_format::depth32f);

        for (uint32 i = 0; i < k_material_count; ++i) {
            m_materials[i] = rm->load_material(k_material_names[i]);
        }

        // Reset to default for other passes (UI, etc.)
        rm->set_material_load_params({}, 1, rhi::pixel_format::depth32f);

        m_skybox_mt = rm->load_material(k_skybox_material_name);
        for (uint32 i = 0; i < k_depth_mode_count; ++i) {
            m_grid_mt[i] = rm->load_material(k_grid_material_names[i]);
        }

        m_white_tex = rm->default_texture(default_texture_type::white);

        logger.debug("debug_render_pass created");
    }

    debug_render_pass::~debug_render_pass() noexcept
    {
        auto* rm = m_rs->resource_manager();
        for (auto& m : m_materials) {
            rm->release_material(m);
        }

        rm->release_material(m_skybox_mt);
        for (auto& m : m_grid_mt) {
            rm->release_material(m);
        }

        logger.debug("debug_render_pass destroyed");
    }

    void debug_render_pass::upload(frame_context& ctx)
    {
        m_vertices.clear();
        m_order.clear();
        m_draws.clear();

        m_grids.clear();
        m_skybox_tex = {};

        const auto* dd = ctx.frame_data().try_get_data<fd_debug_draw_data>();
        if (!dd) {
            return;
        }

        const auto& data = dd->data;

        for (const auto& s : data.get<debug_skybox_t>()) {
            m_skybox_tex = s.cubemap;
        }
        for (const auto& g : data.get<debug_grid_t>()) {
            m_grids.push_back(g);
        }

        const auto  prim_span = data.get<debug_draw_primitive_t>();
        const auto  vert_span = data.get<debug_vertex3d_t>();
        const auto* prims = prim_span.data();
        const auto* verts = vert_span.data();

        if (prim_span.size() == 0) {
            return;
        }

        // 1. Valid primitives only
        m_order.reserve(prim_span.size());
        for (uint32 i = 0; i < prim_span.size(); ++i) {
            if (topology_index(prims[i].verts.size) == 0xFFFFFFFF) {
                logger.warning("debug primitive with {} vertices skipped", prims[i].verts.size);
                continue;
            }
            m_order.push_back(i);
        }

        if (m_order.empty()) {
            return;
        }

        // 2. Stable sort: submission order is kept inside one group
        std::stable_sort(
            m_order.begin(), m_order.end(),
            [prims](uint32 a, uint32 b) { return sort_key(prims[a]) < sort_key(prims[b]); }
        );

        // 3. Flat vertex array in draw order + draw calls
        m_vertices.reserve(vert_span.size());

        for (const uint32 idx : m_order) {
            const auto& p = prims[idx];

            const uint32 mat = material_index(p);
            const auto   tex = p.tex.valid() ? p.tex : m_white_tex;

            if (m_draws.empty() || m_draws.back().material != mat || m_draws.back().tex != tex) {
                m_draws.push_back(draw_call_t{static_cast<uint32>(m_vertices.size()), 0, mat, tex});
            }

            for (uint32 k = 0; k < p.verts.size; ++k) {
                m_vertices.push_back(verts[p.verts.first + k]);
            }
            m_draws.back().count += p.verts.size;
        }

        // 4. Upload to GPU
        // TODO: replace with the universal ctx mechanism for uploading vertex data
        auto& vsb = ctx.vertex_stream_buffer();

        const auto bytes = sizeof(debug_vertex3d_t) * m_vertices.size();
        const auto slice = vsb.slice<uint8>(bytes);
        slice.data().copy_from(m_vertices.data(), bytes);

        for (uint32 i = 0; i < 4; ++i) {
            m_bind_buffers[i] = rhi::vertex_buffer_binding{slice.gpu_buffer(), static_cast<uint32>(slice.offset_bytes())};
        }
    }

    void debug_render_pass::execute(frame_context& ctx)
    {
        auto& cmds = ctx.commands();
        cmds.push_debug_group("DebugDraw");

        auto* rm = m_rs->resource_manager();

        // 1. Skybox
        if (m_skybox_tex.valid()) {
            const auto smp_sky = rm->sampler(sampler_preset::trilinear_clamp);
            cmds.bind_pipeline(m_skybox_mt->gpu_pipeline());
            cmds.bind_shader_textures(rhi::texture_binding{m_skybox_tex, smp_sky, 0});
            cmds.draw(36);
        }

        // 2. Grids
        for (const auto& g : m_grids) {
            const auto& s = g.style;
            cmds.bind_pipeline(m_grid_mt[depth_mode_index(g.test)]->gpu_pipeline());
            cmds.push_constant(gpu_grid_t{g.transform, s.minor_color, s.major_color, s.axis_u_color, s.axis_v_color, s.minor_line_width, s.major_line_width, s.axis_line_width, s.minor_step, s.major_step});
            cmds.draw(6);
        }

        // Debug primitives
        uint32              cur_material = k_invalid_material;
        rhi::texture_handle cur_tex{};
        const auto          smp = rm->sampler(sampler_preset::linear_clamp);

        for (const auto& d : m_draws) {
            // Pipeline, buffers and textures are re-bound after a pipeline change
            // (not sure the RHI keeps bindings between pipelines)
            const bool material_changed = d.material != cur_material;

            if (material_changed) {
                cmds.bind_pipeline(m_materials[d.material]->gpu_pipeline());
                cmds.bind_vertex_buffers(m_bind_buffers);
                cur_material = d.material;
            }

            if (material_changed || d.tex != cur_tex) {
                const rhi::texture_binding tb[] = {
                    rhi::texture_binding{d.tex, smp, 0},
                };
                cmds.bind_shader_textures(tb);
                cur_tex = d.tex;
            }

            // gl_VertexID in the shader already includes first_vertex
            cmds.draw(d.count, d.first, 1, 0);
        }

        // Cleanup after rendering
        m_vertices.clear();
        m_order.clear();
        m_draws.clear();
        m_grids.clear();
        m_skybox_tex = {};

        cmds.pop_debug_group();
    }

} // namespace tavros::renderer
