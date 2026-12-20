#include <tavros/ui/visual/ui_painter.hpp>

#include <tavros/ui/ui_context.hpp>

namespace tavros::ui
{
    namespace
    {
        template<typename Func>
        void for_each_visible_glyph(const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip_box, float atlas_pad, bool skip_whitespaces, Func&& func)
        {
            lines.view<const renderer::text_line_c>().each([&](const renderer::text_line_c& line) {
                const auto local = line.box();
                const auto box = geometry::aabb2(local.min.x + origin.x, local.min.y + origin.y, local.max.x + origin.x, local.max.y + origin.y);

                if (!clip_box.intersects(box)) {
                    return;
                }

                text.view<const renderer::glyph_c, const renderer::rect_layout_c, const renderer::position2d_c, const renderer::glyph_style_c>().each_n(
                    line.first_glyph_index, line.glyph_count,
                    [&](const renderer::glyph_c& g, const renderer::rect_layout_c& l, const renderer::position2d_c& p, const renderer::glyph_style_c& s) {
                        if (skip_whitespaces && core::is_unicode_whitespace(g.codepoint)) {
                            return;
                        }

                        const auto pad = atlas_pad * g.size;
                        const auto size = l.value.size() + pad * 2.0f;
                        const auto pos = math::vec2(p.value.x + l.value.left - pad, p.value.y + l.value.top - pad) + origin;
                        const auto bounds = geometry::aabb2(pos.x, pos.y, pos.x + size.width, pos.y + size.height);

                        if (!clip_box.intersects(bounds)) {
                            return;
                        }

                        func(g, l, p, s, bounds);
                    }
                );
            });
        }

        inline geometry::aabb2 round_bounds(const geometry::aabb2& bounds) noexcept
        {
            return geometry::aabb2(
                std::round(bounds.min.x),
                std::round(bounds.min.y),
                std::round(bounds.max.x),
                std::round(bounds.max.y)
            );
        }
    } // namespace

    ui_painter::ui_painter(ui_context* ctx) noexcept
        : m_ctx(ctx)
    {
        TAV_ASSERT(m_ctx);
    }

    void ui_painter::draw_text(const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip_box)
    {
        const auto& atlas = m_ctx->font_atlas();
        const auto  atlas_texture = m_ctx->font_texture();
        auto&       r = m_ctx->ui_renderer();

        const auto atlas_pad = atlas.sdf_padding_pixels() / atlas.sdf_scale_pixels();

        for_each_visible_glyph(
            text, lines, origin, clip_box, atlas_pad, true,
            [&](const renderer::glyph_c& g, const renderer::rect_layout_c&, const renderer::position2d_c&, const renderer::glyph_style_c& s, const geometry::aabb2& bounds) {
                const auto entries = atlas.entries(g.font);
                const auto index = g.font->find_glyph(g.codepoint);
                const auto rect = entries[index];
                const auto entry = math::vec4(rect.left, rect.top, rect.width, rect.height);
                const auto pad = atlas_pad * g.size;

                r.sdf(bounds, atlas_texture, entry, pad).fill_color(s.color).draw();
            }
        );
    }

    void ui_painter::draw_debug_text_bounds(const renderer::text_archetype& text, const renderer::text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 bbox, geometry::aabb2 clip_box)
    {
        const auto& atlas = m_ctx->font_atlas();
        auto&       r = m_ctx->ui_renderer();

        const auto atlas_pad = atlas.sdf_padding_pixels() / atlas.sdf_scale_pixels();
        const auto scale = r.scale();
        const auto pixel_size = 1.0f / r.scale();

        auto draw_frame = [&](const geometry::aabb2& bounds) {
            const auto min_x = std::round(bounds.min.x * scale) / scale;
            const auto min_y = std::round(bounds.min.y * scale) / scale;
            const auto max_x = std::round(bounds.max.x * scale) / scale;
            const auto max_y = std::round(bounds.max.y * scale) / scale;
            const auto box = geometry::aabb2{min_x, min_y, max_x, max_y};
            const auto color = bbox.intersects(box) ? k_debug_hit_box_color : k_debug_outside_hit_box_color;
            r.quad(box.expanded(pixel_size)).fill_color(color).cut_quad(box).draw();
        };

        lines.view<const renderer::text_line_c>().each([&](const renderer::text_line_c& line) {
            const auto local = line.box();
            const auto box = geometry::aabb2(local.min.x + origin.x, local.min.y + origin.y, local.max.x + origin.x, local.max.y + origin.y);

            if (!clip_box.intersects(box)) {
                return;
            }

            draw_frame(box);
        });

        // Glyphs: the glyph rect with the SDF padding, the same rect that draw_text() uses.
        // A glyph outside clip_box is not drawn.
        for_each_visible_glyph(
            text, lines, origin, clip_box, atlas_pad, false,
            [&](const renderer::glyph_c&, const renderer::rect_layout_c&, const renderer::position2d_c&, const renderer::glyph_style_c&, const geometry::aabb2& bounds) {
                draw_frame(bounds);
            }
        );
    }

} // namespace tavros::ui
