#include <tavros/ui/visual/painter.hpp>

#include <tavros/ui/ui_context.hpp>

namespace tavros::ui
{

    void painter::draw_debug_text_bounds(
        ui_context&                           ctx,
        const renderer::text_archetype&       text,
        const renderer::text_lines_archetype& lines,
        math::vec2                            origin,
        geometry::aabb2                       bbox
    ) const
    {
        auto& r = ctx.ui_renderer();
        auto  scope = r.push_scissor_rect(ctx.ui_bounds(), false);

        const auto atlas_pad = ctx.font_atlas().sdf_padding_pixels() / ctx.font_atlas().sdf_scale_pixels();
        const auto pixel_size = r.pixel_size();
        const auto clip_box = ctx.ui_bounds();

        auto draw_box = [&](const geometry::aabb2& bounds) {
            const auto box = bounds.snapped(pixel_size);
            const auto color = bbox.intersects(box) ? k_debug_hit_box_color : k_debug_outside_hit_box_color;
            r.quad(box.expanded(pixel_size)).fill_color(color).cut_quad(box).draw();
        };

        // Blue baseline under the glyph advance, one pixel row below the baseline boundary
        auto draw_baseline = [&](math::vec2 pen, float advance) {
            const auto box = geometry::aabb2(pen, math::vec2(pen.x + advance, pen.y + pixel_size));
            r.quad(box).fill_color(0xFFFF6000).draw();
        };

        // Small red cross (5x5 px), centered on the pixel right below the pen position
        auto draw_pen = [&](math::vec2 pen) {
            const auto ps = pixel_size;
            const auto x = std::floor(pen.x / ps) * ps;
            const auto y = pen.y;

            const auto horizontal = geometry::aabb2(math::vec2(x - ps * 2.0f, y), math::vec2(x + ps * 3.0f, y + ps));
            const auto vertical = geometry::aabb2(math::vec2(x, y - ps * 2.0f), math::vec2(x + ps, y + ps * 3.0f));

            r.quad(horizontal).fill_color(0xFF0000FF).draw();
            r.quad(vertical).fill_color(0xFF0000FF).draw();
        };

        lines.view<const renderer::text_line_c>().each([&](const renderer::text_line_c& line) {
            const auto baseline = origin.y + line.baseline;
            const auto snapped_baseline = std::floor(baseline / pixel_size + 0.501f) * pixel_size;
            const auto line_origin = math::vec2(origin.x, snapped_baseline - line.baseline);

            const auto line_box = line.box() + line_origin;
            if (!clip_box.intersects(line_box)) {
                return;
            }

            draw_box(line_box);

            const auto glyphs = text.view<const renderer::glyph_c, const renderer::rect_layout_c, const renderer::position2d_c>();

            // Pass 1: glyph boxes and baselines
            glyphs.each_n(
                line.first_glyph_index, line.glyph_count,
                [&](const renderer::glyph_c& g, const renderer::rect_layout_c& l, const renderer::position2d_c& p) {
                    const auto pad = atlas_pad * g.size;
                    const auto size = l.value.size() + pad * 2.0f;
                    const auto pos = math::vec2(p.value.x + l.value.left - pad, p.value.y + l.value.top - pad) + line_origin;
                    const auto glyph_box = geometry::aabb2(pos, pos + size);

                    if (!clip_box.intersects(glyph_box)) {
                        return;
                    }

                    draw_box(glyph_box);
                    draw_baseline(math::vec2(p.value.x + line_origin.x, snapped_baseline), g.step_x);
                }
            );

            // Pass 2: pen positions, on top so that the next glyph does not cover them
            glyphs.each_n(
                line.first_glyph_index, line.glyph_count,
                [&](const renderer::glyph_c&, const renderer::rect_layout_c&, const renderer::position2d_c& p) {
                    draw_pen(math::vec2(p.value.x + line_origin.x, snapped_baseline));
                }
            );
        });
    }

    void painter::draw_debug_rect(ui_context& ctx, geometry::aabb2 rect, float thickness_px, math::color32 color) const
    {
        auto&      r = ctx.ui_renderer();
        auto       scope = r.push_scissor_rect(ctx.ui_bounds(), false);
        const auto px_size = r.pixel_size();
        r.quad(rect.expanded(px_size * thickness_px).snapped(px_size)).cut_quad(rect.snapped(px_size)).fill_color(color).draw();
    }

} // namespace tavros::ui
