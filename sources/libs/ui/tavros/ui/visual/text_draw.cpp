#include <tavros/ui/visual/text_draw.hpp>

#include <tavros/ui/ui_context.hpp>

namespace tavros::ui
{

    void draw_text(ui_context& ctx, renderer::rich_text& text, math::vec2 origin, std::optional<math::color32> color)
    {
        auto& r = ctx.ui_renderer();
        auto  tex = ctx.font_texture();
        auto  shadow_color = ctx.style().text_shadow;

        const auto& atlas = ctx.font_atlas();
        const auto  atlas_pad = atlas.sdf_padding_pixels() / atlas.sdf_scale_pixels();

        text.text().view<const renderer::glyph_c, const renderer::rect_layout_c, const renderer::position2d_c, const renderer::glyph_style_c>().each(
            [&](const renderer::glyph_c& g, const renderer::rect_layout_c& l, const renderer::position2d_c& p, const renderer::glyph_style_c& st) {
                const auto pad = atlas_pad * g.size;
                const auto size = l.value.size() + pad * 2.0f;
                const auto pos = math::vec2(p.value.x + l.value.left - pad, p.value.y + l.value.top - pad) + origin;
                const auto bounds = geometry::aabb2(pos.x, pos.y, pos.x + size.width, pos.y + size.height);

                const auto entries = atlas.entries(g.font);
                const auto index = g.font->find_glyph(g.codepoint);
                const auto rect = entries[index];
                const auto entry = math::vec4(rect.left, rect.top, rect.width, rect.height);

                if (!st.outline_color.is_transparent()) {
                    r.sdf(bounds, tex, entry, pad)
                        .fill_color(st.outline_color)
                        .cut_sdf(bounds, tex, entry)
                        .shadow(0.0f, 2.0f)
                        .draw();
                }

                r.sdf(bounds, tex, entry, pad)
                    .fill_color(color ? *color : st.fill_color)
                    .draw();
            }
        );
    }

} // namespace tavros::ui
