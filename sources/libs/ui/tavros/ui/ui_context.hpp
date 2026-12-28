#pragma once

#include <tavros/assets/font/font_atlas.hpp>
#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/widgets/base.hpp>
#include <tavros/ui/visual/painter.hpp>
#include <tavros/ui/visual/debug_overlay.hpp>

namespace tavros::ui
{

    class ui_context;

    /**
     * @brief What a widget may use while updating its state.
     */
    class update_context : core::noncopyable
    {
    public:
        explicit update_context(ui_context* ctx) noexcept;
        ~update_context() noexcept = default;

        math::vec2 mouse_pos() const noexcept;

        aabb2 ui_bounds() const noexcept;

        float pixel_size() const noexcept;

        float delta_time() const noexcept;

        static constexpr float pt_to_dp(float pt) noexcept
        {
            constexpr float k_dp_per_pt = 96.0f / 72.0f;
            return pt * k_dp_per_pt;
        }

        /**
         * @brief Loads a font and requests its glyphs. The atlas is baked later, by the root.
         * @return The font, or the default font on failure.
         */
        const assets::font* load_font(core::string_view path);

        const assets::font* default_font() const noexcept;

    private:
        ui_context* m_ctx;
    };


    /**
     * @brief What a widget may use while drawing. Nothing can be loaded from here.
     */
    class draw_context : core::noncopyable
    {
    public:
        explicit draw_context(ui_context* ctx);
        ~draw_context() noexcept = default;

        renderer::ui_renderer& renderer() noexcept;

        const ui::painter& painter() const noexcept;

        aabb2 ui_bounds() const noexcept;

        const assets::font_atlas& font_atlas() const noexcept;

        /**
         * @brief Atlas rectangle of the glyph (x, y, width, height) in pixels.
         * @return Zero rectangle if the glyph is not in the atlas.
         */
        math::vec4 atlas_entry(const assets::font* font, char32 codepoint) const noexcept;

        renderer::rhi::texture_handle font_texture() const noexcept;

        debug_overlay& overlay() noexcept;

    private:
        ui_context*                   m_ctx;
        renderer::ui_renderer         m_ui_renderer;
        core::unique_ptr<ui::painter> m_painter;
        debug_overlay                 m_debug_overlay;
    };


    /**
     * @brief Shared resources of the UI. Owned by the root, widgets get only the narrow contexts.
     */
    class ui_context : core::noncopyable
    {
    public:
        explicit ui_context(core::shared_ptr<renderer::render_system> rs);
        ~ui_context() noexcept = default;

        update_context& update_ctx() noexcept
        {
            return m_update_context;
        }

        draw_context& draw_ctx() noexcept
        {
            return m_draw_context;
        }

        const assets::font* load_font(core::string_view path);

        const assets::font* default_font() const noexcept;

        const assets::font_atlas& font_atlas() const noexcept;

        renderer::rhi::texture_handle font_texture() const noexcept;

        /**
         * @brief Bakes the atlas if the set of fonts has changed.
         * @note Call once per frame: after loading and before the first draw.
         */
        void update_font_atlas();

        float pixel_size() noexcept
        {
            return m_draw_context.renderer().pixel_size();
        }

        void set_delta_time(float dt) noexcept
        {
            m_delta_time = dt;
        }

        float delta_time() const noexcept
        {
            return m_delta_time;
        }

        void set_ui_bounds(aabb2 bounds) noexcept
        {
            m_ui_bounds = bounds;
        }

        aabb2 ui_bounds() const noexcept
        {
            return m_ui_bounds;
        }

        void set_mouse_pos(math::vec2 pos) noexcept
        {
            m_mouse_pos = pos;
        }

        math::vec2 mouse_pos() const noexcept
        {
            return m_mouse_pos;
        }

    private:
        // The order matters: the contexts use the members above them while being constructed
        core::shared_ptr<renderer::render_system> m_rs;
        assets::font_atlas                        m_font_atlas;
        renderer::texture_ref                     m_font_texture;

        update_context m_update_context;
        draw_context   m_draw_context;
        float          m_delta_time;

        math::vec2 m_mouse_pos;
        aabb2      m_ui_bounds;
    };

} // namespace tavros::ui
