#pragma once

#include <tavros/assets/font/font_atlas.hpp>
#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/base.hpp>
#include <tavros/ui/visual/ui_style.hpp>

namespace tavros::ui
{

    struct debug_draw_info
    {
        bool          debug_draw = false;
        math::color32 content_box_color = math::color32(0x60FFC97F);
        math::color32 padding_box_color = math::color32(0x60C5FF7F);
        math::color32 border_box_color = math::color32(0x60ED7FFF);
        math::color32 margin_box_color = math::color32(0x607FE9FF);
        math::color32 hit_box_color = math::color32(0xFF8EFF7F);
        float         hit_box_line_thickness = 2.0f;
    };

    class ui_context : core::noncopyable
    {
    public:
        ui_context(core::shared_ptr<renderer::render_system> rs) noexcept;
        ~ui_context() noexcept = default;

        renderer::render_system& render_system() const noexcept;

        renderer::ui_renderer& ui_renderer() noexcept;

        void set_debug_draw_enabled(bool enabled) noexcept;

        const debug_draw_info& debug_info() const noexcept;
        debug_draw_info&       debug_info() noexcept;

        void set_dpi(float dpi) noexcept
        {
            m_dpi = dpi;
        }

        float dpi() const noexcept
        {
            return m_dpi;
        }

        float pt_to_px(float pt) const noexcept
        {
            return pt * m_dpi / 72.0f;
        }

        const ui_style& style() const noexcept
        {
            return m_style;
        }

        void set_style(const ui_style& style) noexcept
        {
            m_style = style;
            ++m_style_revision;
        }

        /// Changes on every set_style(). Widgets use it to re-apply metrics.
        uint32 style_revision() const noexcept
        {
            return m_style_revision;
        }

        const assets::font_atlas& font_atlas() const noexcept
        {
            return m_font_atlas;
        }

        renderer::rhi::texture_handle font_texture() const noexcept
        {
            return m_fonts_texture.is_ready() ? m_fonts_texture->gpu_texture() : renderer::rhi::texture_handle{};
        }

        const assets::font* load_font(core::string_view path)
        {
            const auto* fnt = m_rs->resource_manager()->try_get_font(path);
            const auto* ret = fnt ? fnt : m_rs->resource_manager()->default_font();
            m_font_atlas.register_font(ret);
            update_font_atlas();
            return ret;
        }

        void update_font_atlas()
        {
            if (!m_font_atlas.need_to_recreate_atlas()) {
                return;
            }

            auto atlas = m_font_atlas.invalidate_old_and_bake_new_atlas(64.0f, 16.0f);

            renderer::texture_desc::texture_load_params load_params;
            load_params.width = atlas.width();
            load_params.height = atlas.height();
            load_params.gen_mipmaps = true;
            load_params.type = renderer::rhi::texture_type::texture_2d;
            load_params.pixel_format = renderer::rhi::pixel_format::r8sn;

            renderer::texture_desc desc("UIFontAtlas", load_params);

            if (m_fonts_texture) {
                m_rs->resource_manager()->release_texture(m_fonts_texture);
            }

            m_fonts_texture = m_rs->resource_manager()->create_texture(atlas, desc);
        }

    private:
        core::shared_ptr<renderer::render_system> m_rs;
        debug_draw_info                           m_debug_info;
        renderer::ui_renderer                     m_ui_renderer;
        ui_style                                  m_style;
        uint32                                    m_style_revision = 1;
        float                                     m_dpi = 48.0f;
        assets::font_atlas                        m_font_atlas;
        renderer::texture_ref                     m_fonts_texture;
    };

} // namespace tavros::ui
