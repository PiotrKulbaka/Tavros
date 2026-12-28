#pragma once

#include <tavros/ui/widgets/base.hpp>

namespace tavros::ui
{
    class draw_context;

    class painter
    {
    public:
        virtual ~painter() noexcept = default;

        virtual void draw_surface(draw_context& ctx, geometry::aabb2 box, visual_state state) const = 0;

        virtual void draw_text(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip, visual_state state) const = 0;

        virtual void draw_icon(draw_context& ctx, icon_kind icon, geometry::aabb2 box, visual_state state) const = 0;

        virtual void draw_selection(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, size_t first_glyph, size_t glyph_count, math::vec2 origin, geometry::aabb2 clip, visual_state state) const = 0;

        virtual void draw_caret(draw_context& ctx, geometry::aabb2 caret, geometry::aabb2 clip, visual_state state) const = 0;

        void draw_debug_text_bounds(draw_context& ctx, const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 bbox) const;

        void draw_debug_rect(draw_context& ctx, geometry::aabb2 rect, float thickness_px, math::color32 color) const;
    };

}; // namespace tavros::ui
