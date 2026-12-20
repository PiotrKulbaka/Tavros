#pragma once

#include <tavros/assets/font/font_atlas.hpp>
#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/base.hpp>
#include <tavros/ui/visual/ui_painter.hpp>

#include <tavros/ui/visual/debug_overlay.hpp>

namespace tavros::ui
{

    class widget;

    class ui_context : core::noncopyable
    {
    public:
        ui_context(core::shared_ptr<renderer::render_system> rs) noexcept;
        ~ui_context() noexcept = default;

        renderer::render_system& render_system() const noexcept;

        renderer::ui_renderer& ui_renderer() noexcept;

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

        void set_delta_time(float dt) noexcept
        {
            m_delta_time = dt;
        }

        float delta_time() const noexcept
        {
            return m_delta_time;
        }

        const assets::font_atlas& font_atlas() const noexcept;

        renderer::rhi::texture_handle font_texture() const noexcept;

        const assets::font* default_font() const noexcept
        {
            return m_rs->resource_manager()->default_font();
        }

        const assets::font* load_font(core::string_view path);

        void update_font_atlas();

        ui_painter& painter() noexcept
        {
            return m_painter;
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

        debug_overlay& overlay() noexcept
        {
            return m_debug_overlay;
        }

    private:
        core::shared_ptr<renderer::render_system> m_rs;

        renderer::ui_renderer m_ui_renderer;
        float                 m_dpi = 48.0f;
        float                 m_delta_time = 0.0f;
        assets::font_atlas    m_font_atlas;
        renderer::texture_ref m_fonts_texture;
        ui_painter            m_painter;

        math::vec2    m_mouse_pos = {0.0f, 0.0f};
        aabb2         m_ui_bounds = {0.0f, 0.0f, 0.0f, 0.0f};
        debug_overlay m_debug_overlay;

        widget* m_hovered = nullptr;
        widget* m_captured = nullptr;
        widget* m_keyboard_focus = nullptr;
    };

} // namespace tavros::ui
