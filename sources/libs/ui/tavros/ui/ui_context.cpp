#include <tavros/ui/ui_context.hpp>

#include <tavros/ui/visual/flat_painter.hpp>
#include <tavros/core/debug/assert.hpp>
#include <tavros/core/logger/logger.hpp>

namespace tavros::ui
{

    ui_context::ui_context(core::shared_ptr<renderer::render_system> rs) noexcept
        : m_rs(std::move(rs))
        , m_debug_overlay(this)
    {
        TAV_ASSERT(m_rs);
        m_painter = core::make_unique<flat_painter>();
    }

    renderer::render_system& ui_context::render_system() const noexcept
    {
        return *m_rs;
    }

    renderer::ui_renderer& ui_context::ui_renderer() noexcept
    {
        return m_ui_renderer;
    }

    const assets::font_atlas& ui_context::font_atlas() const noexcept
    {
        return m_font_atlas;
    }

    renderer::rhi::texture_handle ui_context::font_texture() const noexcept
    {
        return m_fonts_texture.is_ready() ? m_fonts_texture->gpu_texture() : renderer::rhi::texture_handle{};
    }

    const assets::font* ui_context::load_font(core::string_view path)
    {
        const auto* fnt = m_rs->resource_manager()->load_font(path);
        const auto* ret = fnt ? fnt : m_rs->resource_manager()->default_font();
        m_font_atlas.register_font(ret);
        update_font_atlas();
        return ret;
    }

    void ui_context::update_font_atlas()
    {
        if (!m_font_atlas.need_to_recreate_atlas()) {
            return;
        }

        auto atlas = m_font_atlas.invalidate_old_and_bake_new_atlas(32.0f, 6.0f);

        if (atlas.width() == 0 || atlas.height() == 0) {
            return;
        }

        renderer::texture_desc::texture_load_params load_params;
        load_params.width = atlas.width();
        load_params.height = atlas.height();
        load_params.gen_mipmaps = false;
        load_params.type = renderer::rhi::texture_type::texture_2d;
        load_params.pixel_format = renderer::rhi::pixel_format::r8sn;

        renderer::texture_desc desc("UIFontAtlas", load_params);

        tavros::core::logger::print_debug("ui_context", "Create new atlas texture");
        const auto new_texture = m_rs->resource_manager()->create_texture(atlas, desc);
        if (m_fonts_texture) {
            m_rs->resource_manager()->release_texture(m_fonts_texture);
        }
        m_fonts_texture = new_texture;
    }

} // namespace tavros::ui
