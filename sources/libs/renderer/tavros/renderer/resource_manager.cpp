#include <tavros/renderer/resource_manager.hpp>

#include <tavros/core/exception.hpp>
#include <tavros/core/logger/logger.hpp>
#include <tavros/core/debug/debug.hpp>
#include <tavros/renderer/shaders/shader_source_provider.hpp>
#include <tavros/renderer/texture/texture_uploader.hpp>
#include <tavros/renderer/text/font_desc.hpp>

namespace
{
    tavros::core::logger logger("resource_manager");

    namespace rhi = tavros::renderer::rhi;

    using smp_preset_t = tavros::renderer::sampler_preset;
    using smp_create_info = rhi::sampler_create_info;

    constexpr smp_create_info k_nearest_clamp = {
        .filter = {rhi::filter_mode::nearest, rhi::filter_mode::nearest, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge},
    };

    constexpr smp_create_info k_nearest_repeat = {
        .filter = {rhi::filter_mode::nearest, rhi::filter_mode::nearest, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::repeat, rhi::wrap_mode::repeat, rhi::wrap_mode::repeat},
    };

    constexpr smp_create_info k_nearest_mirrored_repeat = {
        .filter = {rhi::filter_mode::nearest, rhi::filter_mode::nearest, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::mirrored_repeat, rhi::wrap_mode::mirrored_repeat, rhi::wrap_mode::mirrored_repeat},
    };

    constexpr smp_create_info k_linear_clamp = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge},
    };

    constexpr smp_create_info k_linear_repeat = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::repeat, rhi::wrap_mode::repeat, rhi::wrap_mode::repeat},
    };

    constexpr smp_create_info k_linear_mirrored_repeat = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::mirrored_repeat, rhi::wrap_mode::mirrored_repeat, rhi::wrap_mode::mirrored_repeat},
    };

    constexpr smp_create_info k_trilinear_clamp = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::linear},
        .wrap_mode = {rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge},
    };

    constexpr smp_create_info k_trilinear_repeat = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::linear},
        .wrap_mode = {rhi::wrap_mode::repeat, rhi::wrap_mode::repeat, rhi::wrap_mode::repeat},
    };

    constexpr smp_create_info k_shadow = {
        .filter = {rhi::filter_mode::nearest, rhi::filter_mode::nearest, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge},
        .depth_compare = rhi::compare_op::less_equal,
    };

    constexpr smp_create_info k_shadow_pcf = {
        .filter = {rhi::filter_mode::linear, rhi::filter_mode::linear, rhi::mipmap_filter_mode::off},
        .wrap_mode = {rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge, rhi::wrap_mode::clamp_to_edge},
        .depth_compare = rhi::compare_op::less_equal,
    };

    struct preset_info
    {
        smp_preset_t           sampler = smp_preset_t::automatic;
        bool                   allow_anisotropy = false;
        const smp_create_info* preset = nullptr;
    };

    constexpr std::array<const preset_info, static_cast<size_t>(smp_preset_t::count)> k_preset_infos = {
        preset_info{smp_preset_t::automatic, true, &k_trilinear_repeat},
        preset_info{smp_preset_t::nearest_clamp, false, &k_nearest_clamp},
        preset_info{smp_preset_t::nearest_repeat, false, &k_nearest_repeat},
        preset_info{smp_preset_t::nearest_mirrored_repeat, false, &k_nearest_mirrored_repeat},
        preset_info{smp_preset_t::linear_clamp, true, &k_linear_clamp},
        preset_info{smp_preset_t::linear_repeat, true, &k_linear_repeat},
        preset_info{smp_preset_t::linear_mirrored_repeat, true, &k_linear_mirrored_repeat},
        preset_info{smp_preset_t::trilinear_clamp, true, &k_trilinear_clamp},
        preset_info{smp_preset_t::trilinear_repeat, true, &k_trilinear_repeat},
        preset_info{smp_preset_t::shadow, false, &k_shadow},
        preset_info{smp_preset_t::shadow_pcf, false, &k_shadow_pcf},
    };

    tavros::assets::image::pixel_format to_im_format(tavros::renderer::rhi::pixel_format fmt) noexcept
    {
        using ipf = tavros::assets::image::pixel_format;
        using rpf = tavros::renderer::rhi::pixel_format;
        switch (fmt) {
        case rpf::r8un:
            return ipf::r8;
        case rpf::rg8un:
            return ipf::rg8;
        case rpf::rgb8un:
            return ipf::rgb8;
        case rpf::rgba8un:
            return ipf::rgba8;
        case rpf::none:
            return ipf::none;
        default:
            return ipf::none;
        }
    }


    class shader_provider : public tavros::renderer::shader_source_provider
    {
    public:
        explicit shader_provider(tavros::core::shared_ptr<tavros::assets::asset_manager> am)
            : m_am(std::move(am))
        {
        }

        tavros::core::string load(tavros::core::string_view path) override
        {
            return m_am->read_text(path);
        }

    private:
        tavros::core::shared_ptr<tavros::assets::asset_manager> m_am;
    };

    class font_data_provider : public tavros::assets::font_data_provider
    {
    public:
        explicit font_data_provider(tavros::core::shared_ptr<tavros::assets::asset_manager> am)
            : m_am(std::move(am))
        {
        }

        tavros::core::dynamic_buffer<uint8> load(tavros::core::string_view path) override
        {
            return m_am->read_binary(path);
        }

    private:
        tavros::core::shared_ptr<tavros::assets::asset_manager> m_am;
    };

    constexpr const char* k_default_font_name = "Default";

} // namespace


namespace tavros::renderer
{

    resource_manager::resource_manager(rhi::graphics_device* gdevice, core::shared_ptr<assets::asset_manager> am, core::shared_ptr<tef::workspace> ws)
        : m_gdevice(gdevice)
        , m_upctx(gdevice)
        , m_am(am)
        , m_ws(ws)
        , m_sl(std::move(core::make_unique<shader_provider>(am)))
        , m_flip_on_load(false)
        , m_font_lib(core::make_unique<font_data_provider>(am))
    {
        set_material_load_params({});
        create_default_textures();

        const auto* default_font = load_font("builtin://fonts/Consola-Mono.ttf");
        m_font_aliases[k_default_font_name] = default_font;

        for (size_t i = 0; i < k_preset_infos.size(); ++i) {
            auto info = k_preset_infos[i];
            TAV_ASSERT(static_cast<size_t>(info.sampler) == i);
            auto create_info = *info.preset;
            create_info.anisotropy = info.allow_anisotropy ? m_anisotropy : 1.0f;
            auto h = m_gdevice->create_sampler(create_info);
            if (!h) {
                logger.fatal("Failed to create sampler preset {}", i);
            }
            m_samplers.push_back(h);
        }
    }

    resource_manager::~resource_manager() noexcept
    {
        destroy_default_textures();

        for (auto s : m_samplers) {
            m_gdevice->destroy_sampler(s);
        }
    }

    void resource_manager::begin_frame() noexcept
    {
        m_tex_reg.sync();
        m_mt_reg.sync();
        m_rt_reg.sync();

        m_upctx.flush();
    }

    void resource_manager::end_frame() noexcept
    {
    }

    void resource_manager::set_material_load_params(core::buffer_view<const material::vertex_attribute> vert_attribs, uint32 msaa, rhi::pixel_format ds_format) noexcept
    {
        m_mt_load_vert_attribs = vert_attribs;
        m_mt_load_msaa = msaa;
        m_mt_load_ds_format = ds_format;
    }

    rhi::texture_handle resource_manager::default_texture(default_texture_type type) const noexcept
    {
        switch (type) {
        case default_texture_type::white:
            return m_white_texture;
        case default_texture_type::black:
            return m_black_texture;
        case default_texture_type::transparent:
            return m_transparent_texture;
        case default_texture_type::normal:
            return m_normal_texture;
        case default_texture_type::gray:
            return m_gray_texture;
        case default_texture_type::debug:
            return m_debug_texture;
        }
        TAV_UNREACHABLE();
    }

    const assets::font* resource_manager::load_font_file(core::string_view path)
    {
        if (const assets::font* fnt = m_font_lib.try_get(path)) {
            return fnt;
        }

        try {
            return m_font_lib.load(path, path);
        } catch (const core::file_error&) {
            logger.error("Failed to open font file '{}'", path);
        } catch (const core::format_error&) {
            logger.error("Invalid font file '{}'", path);
        }

        return nullptr;
    }

    const assets::font* resource_manager::load_font(core::string_view name)
    {
        if (name.empty()) {
            return default_font();
        }

        if (auto it = m_font_aliases.find(name); it != m_font_aliases.end()) {
            return it->second;
        }

        const assets::font* fnt = nullptr;

        if (auto node = m_ws->resolve_path(name)) {
            font_desc         desc;
            core::diagnostics ds;
            tef::schema<font_desc>::deserialize(node, desc, ds);

            if (ds.total_count() > 0) {
                logger.flush(ds);
            }
            if (ds.error_count() > 0 || ds.fatal_count() > 0) {
                logger.error("Invalid font description '{}'", name);
                return nullptr;
            }

            fnt = load_font_file(desc.path);

            if (fnt && !desc.family.empty()) {
                m_font_aliases.try_emplace(core::string(desc.family), fnt);
            }
        } else {
            fnt = load_font_file(name);
        }

        if (fnt) {
            m_font_aliases.try_emplace(core::string(name), fnt);
        } else {
            logger.error("Failed to load font '{}'", name);
        }

        return fnt;
    }

    const assets::font* resource_manager::try_get_font(core::string_view name)
    {
        if (auto it = m_font_aliases.find(name); it != m_font_aliases.end()) {
            return it->second;
        }
        return nullptr;
    }

    const assets::font* resource_manager::default_font() const noexcept
    {
        return m_font_aliases.at(k_default_font_name);
    }

    texture_ref resource_manager::load_texture(core::string_view name)
    {
        auto slot = m_tex_reg.make_slot(name);

        if (slot.second) {
            texture_desc      desc;
            core::diagnostics ds;

            tavros::tef::schema<texture_desc>::deserialize(m_ws->resolve_path(name), desc, ds);
            if (ds.error_count() > 0 || ds.fatal_count() > 0) {
                logger.error("Failed to load named texture '{}'", name);
                logger.flush(ds);
                m_tex_reg.publish_failed(slot.first);
                return slot.first;
            }

            if (ds.total_count() > 0) {
                logger.flush(ds);
            }

            // Decode image on CPU
            assets::image im;
            try {
                auto im_fmt = to_im_format(desc.load_params().pixel_format);
                auto data = m_am->read_binary(desc.load_params().path);
                im = assets::image::decode(data, im_fmt);
            } catch (const core::file_error&) {
                logger.error("Failed to open image '{}'", desc.load_params().path);
                return slot.first;
            }

            auto tex = core::make_unique<texture>(m_gdevice, m_upctx, im, desc, m_flip_on_load);
            m_tex_reg.publish(slot.first, std::move(tex));
        }

        return slot.first;
    }

    texture_ref resource_manager::create_texture(assets::image_view im, const texture_desc& desc)
    {
        auto slot = m_tex_reg.make_slot(desc.name());

        auto tex = core::make_unique<texture>(m_gdevice, m_upctx, im, desc, m_flip_on_load);
        m_tex_reg.publish(slot.first, std::move(tex));

        return slot.first;
    }

    void resource_manager::release_texture(texture_ref tex)
    {
        m_tex_reg.release(tex);
    }

    material_ref resource_manager::load_material(core::string_view name)
    {
        auto slot = m_mt_reg.make_slot(name);

        if (slot.second) {
            material_desc     desc;
            core::diagnostics ds;

            tavros::tef::schema<material_desc>::deserialize(m_ws->resolve_path(name), desc, ds);
            if (ds.error_count() > 0 || ds.fatal_count() > 0) {
                logger.error("Failed to load material '{}'", name);
                logger.flush(ds);
                m_mt_reg.publish_failed(slot.first);
                return slot.first;
            }

            if (ds.total_count() > 0) {
                logger.flush(ds);
            }

            auto mt = core::make_unique<material>(m_gdevice, desc, m_sl, m_mt_load_vert_attribs, m_mt_load_msaa, m_mt_load_ds_format);
            m_mt_reg.publish(slot.first, std::move(mt));
        }

        return slot.first;
    }

    material_ref resource_manager::create_material(const material_desc& desc)
    {
        auto slot = m_mt_reg.make_slot(desc.name());

        if (slot.second) {
            auto mt = core::make_unique<material>(m_gdevice, desc, m_sl, m_mt_load_vert_attribs, m_mt_load_msaa, m_mt_load_ds_format);
            m_mt_reg.publish(slot.first, std::move(mt));
        }

        return slot.first;
    }

    void resource_manager::release_material(material_ref mt)
    {
        m_mt_reg.release(mt);
    }

    render_target_ref resource_manager::load_render_target(core::string_view name)
    {
        auto slot = m_rt_reg.make_slot(name);

        if (slot.second) {
            render_target_desc desc;
            core::diagnostics  ds;

            tavros::tef::schema<render_target_desc>::deserialize(m_ws->resolve_path(name), desc, ds);
            if (ds.error_count() > 0 || ds.fatal_count() > 0) {
                logger.error("Failed to load named render_target '{}'", name);
                logger.flush(ds);
                m_rt_reg.publish_failed(slot.first);
                return slot.first;
            }

            if (ds.total_count() > 0) {
                logger.flush(ds);
            }

            auto rt = core::make_unique<render_target>(m_gdevice, desc);
            m_rt_reg.publish(slot.first, std::move(rt));
            m_rt_reg.sync();
        }

        return slot.first;
    }

    render_target_ref resource_manager::create_render_target(const render_target_desc& desc)
    {
        auto slot = m_rt_reg.make_slot(desc.name());

        if (slot.second) {
            auto rt = core::make_unique<render_target>(m_gdevice, desc);
            m_rt_reg.publish(slot.first, std::move(rt));
            m_rt_reg.sync();
        }

        return slot.first;
    }

    void resource_manager::release_render_target(render_target_ref rt)
    {
        m_rt_reg.release(rt);
    }

    rhi::sampler_handle resource_manager::sampler(sampler_preset preset) const noexcept
    {
        return m_samplers[static_cast<uint32>(preset)];
    }

    void resource_manager::create_default_textures()
    {
        auto create_texture = [this](core::string_view label, core::buffer_view<const uint8> data, uint32 side_size) -> rhi::texture_handle {
            const auto fmt = rhi::pixel_format::rgba8un;
            auto       tex = m_gdevice->create_texture(
                rhi::texture_create_info{
                          .label = label,
                          .type = rhi::texture_type::texture_2d,
                          .format = fmt,
                          .width = side_size,
                          .height = side_size,
                          .usage = rhi::k_default_texture_usage,
                }
            );
            assets::image_view im(data, side_size, side_size, to_im_format(fmt));
            texture_uploader::upload_2d(tex, im, {}, 0, m_upctx, m_flip_on_load);
            return tex;
        };

        uint8 white_data[] = {0xFF, 0xFF, 0xFF, 0xFF};
        m_white_texture = create_texture("$white", {white_data, 4}, 1);
        uint8 black_data[] = {0x00, 0x00, 0x00, 0xFF};
        m_black_texture = create_texture("$black", {black_data, 4}, 1);
        uint8 transparent_data[] = {0x00, 0x00, 0x00, 0x00};
        m_transparent_texture = create_texture("$transparent", {transparent_data, 4}, 1);
        uint8 normal_data[] = {0x80, 0x80, 0xFF, 0xFF};
        m_normal_texture = create_texture("$normal", {normal_data, 4}, 1);
        uint8 gray_data[] = {0x80, 0x80, 0x80, 0xFF};
        m_gray_texture = create_texture("$gray", {gray_data, 4}, 1);
        uint8 debug_data[] = {0xFF, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFF};
        m_debug_texture = create_texture("$debug", {debug_data, 16}, 2);
    }

    void resource_manager::destroy_default_textures()
    {
        m_gdevice->safe_destroy(m_white_texture);
        m_gdevice->safe_destroy(m_black_texture);
        m_gdevice->safe_destroy(m_transparent_texture);
        m_gdevice->safe_destroy(m_normal_texture);
        m_gdevice->safe_destroy(m_gray_texture);
        m_gdevice->safe_destroy(m_debug_texture);
    }

} // namespace tavros::renderer
