#include <tavros/renderer/text/rich_text.hpp>

namespace tavros::renderer
{

    rich_text::rich_text() noexcept
        : m_dirty(true)
        , m_metrics_dirty(false)
        , m_line_wrap_width(-1.0f)
        , m_text_align(text_align::left)
        , m_line_spacing(1.0f)
        , m_snap_y(0.0f)
        , m_aabb{}
    {
    }

    void rich_text::set_default_text_style(text_style style) noexcept
    {
        m_default_style = style;
    }

    void rich_text::set_line_spacing(float spacing) noexcept
    {
        if (m_line_spacing != spacing) {
            m_line_spacing = spacing;
            m_dirty = true;
        }
    }

    float rich_text::line_spacing() const noexcept
    {
        return m_line_spacing;
    }

    void rich_text::set_line_wrap_width(float width) noexcept
    {
        if (width != m_line_wrap_width) {
            m_line_wrap_width = width;
            m_dirty = true;
        }
    }

    float rich_text::line_wrap_width() const noexcept
    {
        return m_line_wrap_width;
    }

    void rich_text::set_text_align(text_align align) noexcept
    {
        if (align != m_text_align) {
            m_text_align = align;
            m_dirty = true;
        }
    }

    text_align rich_text::alignment() const noexcept
    {
        return m_text_align;
    }

    void rich_text::append_text(core::string_view str, text_style style)
    {
        TAV_ASSERT(style.font);

        if (!str.empty()) {
            const auto begin = m_glyphs.size();
            text_builder::append_text(m_glyphs, str, style.font, style.size);
            const auto end = m_glyphs.size();
            const auto count = end - begin;
            m_glyphs.view<glyph_style_c>().each_n(begin, count, [&](glyph_style_c& gs) {
                gs.color = style.color;
            });
            m_dirty = true;
            m_metrics_dirty = true;
        }
    }

    void rich_text::set_text(core::string_view str, text_style style)
    {
        clear();
        append_text(str, style);
    }

    void rich_text::set_text_color(math::color32 color) noexcept
    {
        m_glyphs.view<glyph_style_c>().each([&](glyph_style_c& gs) { gs.color = color; });
    }

    void rich_text::clear() noexcept
    {
        m_glyphs.clear();
        m_lines.clear();
        m_dirty = true;
        m_metrics_dirty = false;
    }

    bool rich_text::empty() const noexcept
    {
        return m_glyphs.empty();
    }

    size_t rich_text::glyph_count() const noexcept
    {
        return m_glyphs.size();
    }

    void rich_text::shrink_to_fit()
    {
        m_glyphs.shrink_to_fit();
        m_glyphs.shrink_to_fit();
        m_lines.shrink_to_fit();
    }

    bool rich_text::is_dirty() const noexcept
    {
        return m_dirty;
    }

    geometry::aabb2 rich_text::layout(float snap_y) noexcept
    {
        if (m_snap_y != snap_y) {
            m_snap_y = snap_y;
            m_dirty = true;
        }
        // The metrics are resolved once after the glyphs are added, not on every call
        if (m_metrics_dirty) {
            text_builder::resolve_metrics(m_glyphs, 0, m_glyphs.size());
            m_metrics_dirty = false;
        }
        if (m_dirty) {
            if (m_default_style.font) {
                float ascent_y = m_default_style.font->get_font_metrics().ascent_y * m_default_style.size;
                float descent_y = m_default_style.font->get_font_metrics().descent_y * m_default_style.size;
                text_line_breaker::break_lines(m_glyphs, m_lines, m_line_wrap_width, ascent_y, descent_y);
            } else {
                text_line_breaker::break_lines(m_glyphs, m_lines, m_line_wrap_width);
            }
            m_aabb = text_layouter::layout(m_glyphs, m_lines, m_text_align, m_line_spacing, snap_y);
            m_dirty = false;
        }
        return m_aabb;
    }

    const geometry::aabb2& rich_text::bounds() const noexcept
    {
        return m_aabb;
    }

    const text_archetype& rich_text::glyphs() const noexcept
    {
        return m_glyphs;
    }

    const text_lines_archetype& rich_text::lines() const noexcept
    {
        return m_lines;
    }

} // namespace tavros::renderer