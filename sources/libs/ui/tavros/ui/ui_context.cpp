#include <tavros/ui/ui_context.hpp>

#include <tavros/ui/visual/flat_painter.hpp>
#include <tavros/core/debug/assert.hpp>
#include <tavros/core/logger/logger.hpp>

namespace
{
    constexpr float k_glyph_scale_pix = 32.0f;
    constexpr float k_glyph_sdf_pad_pix = 6.0f;
} // namespace

namespace tavros::ui
{

    // ---------------- update_context ----------------

    update_context::update_context(ui_context* ctx) noexcept
        : m_ctx(ctx)
    {
        TAV_ASSERT(m_ctx);
    }

    math::vec2 update_context::mouse_pos() const noexcept
    {
        return m_ctx->mouse_pos();
    }

    aabb2 update_context::ui_bounds() const noexcept
    {
        return m_ctx->ui_bounds();
    }

    float update_context::pixel_size() const noexcept
    {
        return m_ctx->pixel_size();
    }

    float update_context::delta_time() const noexcept
    {
        return m_ctx->delta_time();
    }

    const assets::font* update_context::load_font(core::string_view path)
    {
        return m_ctx->load_font(path);
    }

    const assets::font* update_context::default_font() const noexcept
    {
        return m_ctx->default_font();
    }

    // ---------------- draw_context ----------------

    draw_context::draw_context(ui_context* ctx)
        : m_ctx(ctx)
        , m_painter(core::make_unique<flat_painter>())
        , m_debug_overlay(ctx->default_font())
    {
        TAV_ASSERT(m_ctx);
    }

    renderer::ui_renderer& draw_context::renderer() noexcept
    {
        return m_ui_renderer;
    }

    const ui::painter& draw_context::painter() const noexcept
    {
        return *m_painter;
    }

    aabb2 draw_context::ui_bounds() const noexcept
    {
        return m_ctx->ui_bounds();
    }

    const assets::font_atlas& draw_context::font_atlas() const noexcept
    {
        return m_ctx->font_atlas();
    }

    math::vec4 draw_context::atlas_entry(const assets::font* font, char32 codepoint) const noexcept
    {
        TAV_ASSERT(font);
        const auto entries = m_ctx->font_atlas().entries(font);
        const auto index = font->find_glyph(codepoint);
        TAV_ASSERT(index < entries.size());
        const auto rect = entries[index];
        return math::vec4(rect.left, rect.top, rect.width, rect.height);
    }

    renderer::rhi::texture_handle draw_context::font_texture() const noexcept
    {
        return m_ctx->font_texture();
    }

    debug_overlay& draw_context::overlay() noexcept
    {
        return m_debug_overlay;
    }

    // ---------------- ui_context ----------------

    ui_context::ui_context(core::shared_ptr<renderer::render_system> rs)
        : m_rs(std::move(rs))
        , m_update_context(this)
        , m_draw_context(this)
    {
        TAV_ASSERT(m_rs);

        // The default font must be drawable even if no widget loads anything
        m_font_atlas.register_font(default_font());
        update_font_atlas();
    }

    const assets::font* ui_context::load_font(core::string_view path)
    {
        const auto* fnt = m_rs->resource_manager()->load_font(path);
        if (!fnt) {
            fnt = default_font();
        }

        // Does nothing for an already registered font
        m_font_atlas.register_font(fnt);
        return fnt;
    }

    const assets::font* ui_context::default_font() const noexcept
    {
        return m_rs->resource_manager()->default_font();
    }

    const assets::font_atlas& ui_context::font_atlas() const noexcept
    {
        return m_font_atlas;
    }

    renderer::rhi::texture_handle ui_context::font_texture() const noexcept
    {
        return m_font_texture.is_ready() ? m_font_texture->gpu_texture() : renderer::rhi::texture_handle{};
    }

    void ui_context::update_font_atlas()
    {
        if (!m_font_atlas.need_to_recreate_atlas()) {
            return;
        }

        auto atlas = m_font_atlas.invalidate_old_and_bake_new_atlas(k_glyph_scale_pix, k_glyph_sdf_pad_pix);
        if (atlas.width() == 0 || atlas.height() == 0) {
            return; // the old texture stays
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
        if (m_font_texture) {
            m_rs->resource_manager()->release_texture(m_font_texture);
        }
        m_font_texture = new_texture;
    }

} // namespace tavros::ui
