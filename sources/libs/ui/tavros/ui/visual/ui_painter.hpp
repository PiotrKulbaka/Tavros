#pragma once

#include <tavros/ui/base.hpp>

namespace tavros::ui
{

    class ui_context;

    class ui_painter
    {
    public:
        ui_painter(ui_context* ctx) noexcept;
        ~ui_painter() noexcept = default;

        void draw_text(const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip_box);

        void draw_debug_text_bounds(const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 bbox, geometry::aabb2 clip_box);

        aabb2 draw_debug_text(core::string_view str, float font_size, math::color32 color, aabb2 bounds);

    private:
        ui_context* m_ctx;
    };

} // namespace tavros::ui
