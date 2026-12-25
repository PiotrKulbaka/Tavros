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
        auto&      r = ctx.ui_renderer();
        const auto atlas_pad = ctx.font_atlas().sdf_padding_pixels() / ctx.font_atlas().sdf_scale_pixels();
        const auto pixel_size = r.pixel_size();
        const auto clip_box = ctx.ui_bounds();

        auto draw_box = [&](const geometry::aabb2& bounds) {
            const auto box = bounds.snapped(pixel_size);
            const auto color = bbox.intersects(box) ? k_debug_hit_box_color : k_debug_outside_hit_box_color;
            r.quad(box.expanded(pixel_size)).fill_color(color).cut_quad(box).draw();
        };

        lines.view<const renderer::text_line_c>().each([&](const renderer::text_line_c& line) {
            const auto line_box = line.box() + origin;
            if (!clip_box.intersects(line_box)) {
                return;
            }

            draw_box(line_box);

            text.view<const renderer::glyph_c, const renderer::rect_layout_c, const renderer::position2d_c>().each_n(
                line.first_glyph_index, line.glyph_count,
                [&](const renderer::glyph_c& g, const renderer::rect_layout_c& l, const renderer::position2d_c& p) {
                    const auto pad = atlas_pad * g.size;
                    const auto size = l.value.size() + pad * 2.0f;
                    const auto pos = math::vec2(p.value.x + l.value.left - pad, p.value.y + l.value.top - pad) + origin;
                    const auto glyph_box = geometry::aabb2(pos, pos + size);

                    if (!clip_box.intersects(glyph_box)) {
                        return;
                    }

                    draw_box(glyph_box);
                }
            );
        });
    }

    void painter::draw_debug_rect(ui_context& ctx, geometry::aabb2 rect, float thickness_px, math::color32 color) const
    {
        auto&      r = ctx.ui_renderer();
        const auto px_size = r.pixel_size();
        r.quad(rect.expanded(px_size * thickness_px).snapped(px_size)).cut_quad(rect.snapped(px_size)).fill_color(color).draw();
    }

} // namespace tavros::ui
