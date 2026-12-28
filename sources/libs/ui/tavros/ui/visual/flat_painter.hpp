#include <tavros/ui/visual/painter.hpp>

#include <tavros/ui/visual/theme.hpp>

namespace tavros::ui
{

    class flat_painter final : public painter, core::noncopyable
    {
    public:
        flat_painter() noexcept;
        ~flat_painter() noexcept override;

        void draw_surface(draw_context& ctx, geometry::aabb2 box, visual_state state) const override;

        void draw_text(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, math::vec2 origin, geometry::aabb2 clip, visual_state state) const override;

        void draw_icon(draw_context& ctx, icon_kind icon, geometry::aabb2 box, visual_state state) const override;

        void draw_selection(draw_context& ctx, const text_archetype& text, const text_lines_archetype& lines, size_t first_glyph, size_t glyph_count, math::vec2 origin, geometry::aabb2 clip, visual_state state) const override;

        void draw_caret(draw_context& ctx, geometry::aabb2 caret, geometry::aabb2 clip, visual_state state) const override;

    private:
        core::unique_ptr<ui_theme> m_theme;
    };

} // namespace tavros::ui
