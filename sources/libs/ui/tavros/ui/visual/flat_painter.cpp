#include <tavros/ui/visual/flat_painter.hpp>

#include <tavros/ui/ui_context.hpp>

namespace tavros::ui
{
    namespace
    {
        constexpr float k_icon_thickness_ratio = 0.12f;
        constexpr float k_icon_min_thickness = 1.5f;

        // The right edge of the glyph in the text space
        template<class View>
        float right_edge(const View& g, size_t i) noexcept
        {
            return g.template component_at<const renderer::position2d_c>(i).value.x
                 + g.template component_at<const renderer::glyph_c>(i).step_x;
        }
    } // namespace

    flat_painter::flat_painter() noexcept
    {
        m_theme = make_default_dark_ui_theme();
    }

    flat_painter::~flat_painter() noexcept
    {
    }

    void flat_painter::draw_surface(draw_context& ctx, geometry::aabb2 box, visual_state state) const
    {
        if (state.has_flag(visual_state_flags::item) && state.has_flag(visual_state_flags::selected)) {
            state &= ~visual_state_flags::item;
        }

        const auto& st = m_theme->style(state);

        const bool draw_focus = state.has_flag(visual_state_flags::focused) && !st.focus.is_transparent();
        const auto draw_background = !state.has_flag(visual_state_flags::no_background) && st.has_background();
        const auto draw_border = !state.has_flag(visual_state_flags::no_border) && st.has_border();
        const auto draw_shadow = st.has_shadow() && (draw_background || draw_border);

        // Nothing to paint: an item at rest costs no draw calls at all
        if (!(draw_focus || draw_background || draw_border || draw_shadow)) {
            return;
        }

        auto& r = ctx.renderer();

        // The round flag overrides the radius of the style, so the inner radius is not the baked one
        const bool round = state.has_flag(visual_state_flags::round_background);
        const auto br = round ? radius4(box.min_side() * 0.5f) : st.border_radius;

        // Shadow: under everything. The box itself is cut out, so a translucent
        // surface does not show the shadow through
        if (draw_shadow) {
            const auto& sh = st.shadow;
            const auto  grow = math::vec2(sh.spread, sh.spread);
            const auto  shadow_box = geometry::aabb2(box.min - grow, box.max + grow) + sh.offset;

            r.rect(shadow_box, br)
                .edge(0.0f, sh.blur)
                .cut_rect(box, br)
                .fill_color(sh.color.color())
                .draw();
        }

        // Focus: the ring around the box. The styles that must not have it (the fill) have a transparent one
        if (draw_focus) {
            r.rect(box, br).edge(0.0f, 2.0f).cut_rect(box, br).fill_color(st.focus.color()).draw();
        }

        if (draw_border) {
            const auto ibr = round ? geometry::to_inner_radius(br, st.border_thickness) : st.inner_radius;
            const auto ib = box.shrinked(st.border_thickness);

            // border
            r.rect(box, br).cut_rect(ib, ibr).fill_color(st.border.color()).draw();

            // background
            if (draw_background) {
                r.rect(ib, ibr).fill_color(st.background.color()).draw();
            }
        } else if (draw_background) {
            // background
            r.rect(box, br).fill_color(st.background.color()).draw();
        }
    }

    void flat_painter::draw_text(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip, visual_state state) const
    {
        const auto& st = m_theme->style(state);

        auto&       r = ctx.renderer();
        const auto  pixel_size = r.pixel_size();
        const auto& atlas = ctx.font_atlas();
        const auto  atlas_pad = atlas.sdf_padding_pixels() / atlas.sdf_scale_pixels();
        const auto  atlas_texture = ctx.font_texture();

        const auto line_view = lines.view<const renderer::text_line_c>();

        const auto fg_c = st.foreground.color();

        // Calls fn(glyph_box, atlas_entry, pad, glyph_style) for every visible glyph.
        // It is used twice: the shadow pass and the text pass
        const auto for_each_visible_glyph = [&](auto&& fn) {
            // TODO: use each_n; find first and last visible lines. Also for glyphs.
            line_view.each([&](const renderer::text_line_c& line) {
                // Put the baseline on the boundary between two pixel rows
                const auto baseline = origin.y + line.baseline;
                const auto snapped_baseline = std::floor(baseline / pixel_size + 0.501f) * pixel_size;
                const auto line_origin = math::vec2(origin.x, snapped_baseline - line.baseline);

                const auto line_box = line.box() + line_origin;
                if (!clip.intersects(line_box)) {
                    return;
                }

                text.view<const renderer::glyph_c, const renderer::rect_layout_c, const renderer::position2d_c, const renderer::glyph_style_c>().each_n(
                    line.first_glyph_index, line.glyph_count,
                    [&](const renderer::glyph_c& g, const renderer::rect_layout_c& l, const renderer::position2d_c& p, const renderer::glyph_style_c& s) {
                        if (core::is_unicode_whitespace(g.codepoint)) {
                            return;
                        }

                        const auto pad = atlas_pad * g.size;
                        const auto pos = math::vec2(
                            p.value.x + l.value.left - pad + origin.x,
                            snapped_baseline + l.value.top - pad
                        );
                        const auto glyph_box = geometry::aabb2(pos, pos + l.value.size() + pad * 2.0f);

                        if (!clip.intersects(glyph_box)) {
                            return;
                        }

                        const auto entry = ctx.atlas_entry(g.font, g.codepoint);

                        fn(glyph_box, entry, pad, s);
                    }
                );
            });
        };

        {
            auto scope = r.push_scissor_rect(clip);
            // Pass 1: the shadow of all the glyphs, so it never covers a neighbour glyph
            if (st.has_text_shadow() && !state.has_flag(visual_state_flags::debug_no_shadow)) {
                const auto sh_c = st.text_shadow.color.color();
                const auto sh_o = st.text_shadow.offset;

                for_each_visible_glyph([&](const geometry::aabb2& glyph_box, const math::vec4& entry, float pad, const renderer::glyph_style_c&) {
                    r.sdf(glyph_box + sh_o, atlas_texture, entry, pad).fill_color(sh_c).draw();
                });
            }

            // Pass 2: the glyphs. The color of a glyph wins over the color of the style
            for_each_visible_glyph([&](const geometry::aabb2& glyph_box, const math::vec4& entry, float pad, const renderer::glyph_style_c& s) {
                const auto cl = s.color.is_transparent() ? fg_c : s.color;
                r.sdf(glyph_box, atlas_texture, entry, pad).fill_color(cl).edge(0.0f, 0.25f).h_ssaa().draw();
            });
        }

        if (state.has_flag(visual_state_flags::debug_hovered)) {
            draw_debug_text_bounds(ctx, text, lines, origin, clip);
        }
    }

    void flat_painter::draw_icon(draw_context& ctx, icon_kind icon, geometry::aabb2 box, visual_state state) const
    {
        if (icon == icon_kind::none) {
            return;
        }

        // Fit to the square and center it. The border is not taken into account:
        // the widget passes the box it wants the icon in
        const auto  size = box.size();
        const float side = std::min(size.x, size.y);
        if (side <= 0.0f) {
            return;
        }
        const auto  center = (box.min + box.max) * 0.5f;
        const auto  origin = math::vec2(center.x - side * 0.5f, center.y - side * 0.5f);
        const auto  color = m_theme->style(state).foreground.color();
        const float thickness = std::max(side * k_icon_thickness_ratio, k_icon_min_thickness);

        // The point of the icon as a part of the square; it is allowed to go outside of [0, 1]
        const auto point = [&](float u, float v) {
            return math::vec2(origin.x + side * u, origin.y + side * v);
        };

        auto&      r = ctx.renderer();
        const auto line = [&](math::vec2 a, math::vec2 b) {
            r.line(a, b, thickness).fill_color(color).draw();
        };

        switch (icon) {
        case icon_kind::none:
            break;

        case icon_kind::check:
            line(point(0.18f, 0.52f), point(0.40f, 0.74f));
            line(point(0.40f, 0.74f), point(0.84f, 0.26f));
            break;

        case icon_kind::dash:
            line(point(0.28f, 0.50f), point(0.72f, 0.50f));
            break;

        case icon_kind::dot: {
            const float dot = side * 0.5f;
            const auto  c = point(0.5f, 0.5f);
            const auto  dot_box = geometry::aabb2(c.x - dot * 0.5f, c.y - dot * 0.5f, c.x + dot * 0.5f, c.y + dot * 0.5f);
            r.rect(dot_box, radius4(dot * 0.5f)).fill_color(color).draw();
        } break;

        case icon_kind::close:
            line(point(0.25f, 0.25f), point(0.75f, 0.75f));
            line(point(0.75f, 0.25f), point(0.25f, 0.75f));
            break;

        case icon_kind::plus:
            line(point(0.20f, 0.50f), point(0.80f, 0.50f));
            line(point(0.50f, 0.20f), point(0.50f, 0.80f));
            break;

        case icon_kind::minus:
            line(point(0.20f, 0.50f), point(0.80f, 0.50f));
            break;

        // The arrows are chevrons: two lines that meet in the tip
        case icon_kind::arrow_up:
            line(point(0.25f, 0.62f), point(0.50f, 0.37f));
            line(point(0.50f, 0.37f), point(0.75f, 0.62f));
            break;

        case icon_kind::arrow_down:
            line(point(0.25f, 0.38f), point(0.50f, 0.63f));
            line(point(0.50f, 0.63f), point(0.75f, 0.38f));
            break;

        case icon_kind::arrow_left:
            line(point(0.62f, 0.25f), point(0.37f, 0.50f));
            line(point(0.37f, 0.50f), point(0.62f, 0.75f));
            break;

        case icon_kind::arrow_right:
            line(point(0.38f, 0.25f), point(0.63f, 0.50f));
            line(point(0.63f, 0.50f), point(0.38f, 0.75f));
            break;
        default:
            TAV_UNREACHABLE();
        }
    }

    void flat_painter::draw_selection(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, size_t first_glyph, size_t glyph_count, math::vec2 origin, geometry::aabb2 clip, visual_state state) const
    {
        // The selection is [first_glyph, first_glyph + glyph_count) in glyph indices
        const size_t total = text.size();
        const size_t sel_begin = std::min(first_glyph, total);
        const size_t sel_end = std::min(first_glyph + glyph_count, total);
        if (sel_begin >= sel_end || lines.size() == 0) {
            return;
        }

        const auto color = m_theme->style(state).text_selection;

        const auto line_view = lines.view<const renderer::text_line_c>();
        const auto g = text.view<const renderer::glyph_c, const renderer::position2d_c>();

        auto&      r = ctx.renderer();
        auto       scope = r.push_scissor_rect(clip);
        const auto pixel_size = r.pixel_size();

        for (size_t li = 0; li < lines.size(); ++li) {
            const auto& line = line_view.component_at<const renderer::text_line_c>(li);

            const size_t line_end = line.first_glyph_index + line.glyph_count;
            if (line_end <= sel_begin) {
                continue;
            }
            if (line.first_glyph_index >= sel_end) {
                break; // the lines go top to bottom, the selection is over
            }

            // The part of the selection that belongs to this line
            const size_t from = std::max(sel_begin, line.first_glyph_index);
            const size_t to = std::min(sel_end, line_end); // exclusive
            if (from >= to) {
                continue;
            }

            const float top = origin.y + line.top();
            const float bottom = origin.y + line.bottom();
            if (top >= clip.max.y) {
                break;
            }
            if (bottom <= clip.min.y) {
                continue;
            }

            const float x_left = g.component_at<const renderer::position2d_c>(from).value.x;
            const float x_right = to < line_end
                                    ? g.component_at<const renderer::position2d_c>(to).value.x
                                    : right_edge(g, to - 1); // the selection reaches the end of the line

            const auto rect = geometry::aabb2(origin.x + x_left, top, origin.x + x_right, bottom).snapped(pixel_size);
            r.quad(rect).fill_color(color).draw();
        }
    }

    void flat_painter::draw_caret(draw_context& ctx, geometry::aabb2 caret, geometry::aabb2 clip, visual_state state) const
    {
        if (!clip.intersects(caret)) {
            return;
        }

        auto& r = ctx.renderer();
        auto  scope = r.push_scissor_rect(clip);
        r.rect(caret.snapped(r.pixel_size())).fill_color(m_theme->style(state).caret).draw();
    }

} // namespace tavros::ui
