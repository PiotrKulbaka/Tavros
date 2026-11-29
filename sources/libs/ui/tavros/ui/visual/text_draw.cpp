#include <tavros/ui/visual/text_draw.hpp>

#include <tavros/ui/ui_context.hpp>

namespace tavros::ui
{

    void draw_text(ui_context& ctx, renderer::rich_text& text, math::vec2 origin, std::optional<math::color32> color)
    {
        auto& r = ctx.ui_renderer();
        auto  tex = ctx.render_system().resource_manager()->fonts_texture();
        auto  shadow_color = ctx.style().text_shadow;

        text.text().view<const renderer::glyph_c, const renderer::atlas_rect_t, const renderer::rect_layout_c, const renderer::position2d_c, const renderer::glyph_style_c>().each(
            [&](const auto& g, const auto& ar, const auto& l, const auto& p, const auto& st) {
                const auto size = l.value.size();
                const auto pos = math::vec2(p.value.x + l.value.left, p.value.y + l.value.top) + origin;
                const auto bounds = geometry::aabb2(pos.x, pos.y, pos.x + size.width, pos.y + size.height);
                const auto atlas = math::vec4(ar.left, ar.top, ar.width, ar.height);

                r.sdf(bounds, tex, atlas, g.sdf_pad_pix)
                    .fill_color(shadow_color)
                    .shadow(0.0f, 2.0f)
                    .draw();

                r.sdf(bounds, tex, atlas, g.sdf_pad_pix)
                    .fill_color(color ? *color : st.fill_color)
                    .draw();
            }
        );
    }

} // namespace tavros::ui
