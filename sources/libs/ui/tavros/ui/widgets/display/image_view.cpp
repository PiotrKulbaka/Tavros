#include <tavros/ui/widgets/display/image_view.hpp>

#include <algorithm>

namespace tavros::ui
{

    namespace
    {
        core::string_view to_string(image_scale_mode scale) noexcept
        {
            switch (scale) {
            case image_scale_mode::scale:
                return "scale";
            case image_scale_mode::fit:
                return "fit";
            case image_scale_mode::fill:
                return "fill";
            }
            TAV_UNREACHABLE();
        }
    } // namespace

    image_view::image_view() noexcept
        : m_kind(kind::none)
        , m_rect(0.0f, 0.0f, 0.0f, 0.0f)
        , m_has_rect(false)
        , m_sdf_pad_size(1.0f)
        , m_scale_mode(image_scale_mode::fit)
        , m_tint(math::colors::k_white)
    {
    }

    void image_view::set_image(renderer::rhi::texture_handle tex) noexcept
    {
        m_kind = kind::image;
        m_tex = tex;
        m_rect = math::vec4(0.0f, 0.0f, 0.0f, 0.0f);
        m_has_rect = false;
        invalidate_layout();
    }

    void image_view::set_image(renderer::rhi::texture_handle tex, math::vec2 pos, math::vec2 size) noexcept
    {
        m_kind = kind::image;
        m_tex = tex;
        m_rect = math::vec4(pos, size);
        m_has_rect = true;
        invalidate_layout();
    }

    void image_view::set_sdf_icon(renderer::rhi::texture_handle tex, math::vec2 pos, math::vec2 size, float sdf_pad_size) noexcept
    {
        m_kind = kind::sdf;
        m_tex = tex;
        m_rect = math::vec4(pos, size);
        m_has_rect = true;
        m_sdf_pad_size = sdf_pad_size;
        invalidate_layout();
    }

    void image_view::clear() noexcept
    {
        m_kind = kind::none;
        invalidate_layout();
    }

    void image_view::set_scale_mode(image_scale_mode mode) noexcept
    {
        m_scale_mode = mode; // layout does not depend on it, only the drawing
    }

    image_scale_mode image_view::scale_mode() const noexcept
    {
        return m_scale_mode;
    }

    void image_view::set_tint(math::color32 color) noexcept
    {
        m_tint = color;
    }

    math::color32 image_view::tint() const noexcept
    {
        return m_tint;
    }

    math::vec2 image_view::measure_content(ui_context&, math::vec2 content_avail) noexcept
    {
        if (m_kind == kind::none) {
            return {0.0f, 0.0f};
        }

        const float aspect = source_aspect();

        if (content_avail.x <= 0.0f || content_avail.y <= 0.0f) {
            return {0.0f, 0.0f};
        }

        const float scale = std::min(
            content_avail.x / aspect,
            content_avail.y
        );

        return {aspect * scale, scale};
    }

    float image_view::source_aspect() const noexcept
    {
        if (!m_has_rect) {
            return 1.0f;
        }
        // rect is (min.x, min.y, max.x, max.y)
        const float w = m_rect.z;
        const float h = m_rect.w;
        return (w > 0.0f && h > 0.0f) ? (w / h) : 1.0f;
    }

    aabb2 image_view::resolve_destination(const aabb2& content) const noexcept
    {
        if (m_scale_mode == image_scale_mode::scale) {
            return content;
        }

        const auto  avail = content.size();
        const float aspect = source_aspect();

        if (avail.x <= 0.0f || avail.y <= 0.0f || aspect <= 0.0f) {
            return aabb2(content.min, content.min);
        }

        // Source dimensions are represented by (aspect, 1).
        // Find the scale factor that fits or fills the available area.
        const float scale_x = avail.x / aspect;
        const float scale_y = avail.y;

        const float scale = m_scale_mode == image_scale_mode::fit
                              ? std::min(scale_x, scale_y)
                              : std::max(scale_x, scale_y);

        const math::vec2 size(aspect * scale, scale);
        const auto       half = size * 0.5f;
        const auto       center = (content.min + content.max) * 0.5f;

        return aabb2(center - half, center + half);
    }

    void image_view::draw(ui_context& ctx, visual_state state)
    {
        const auto content = content_box();

        const bool drawable = m_kind != kind::none
                           && content.size().x > 0.0f && content.size().y > 0.0f
                           && !m_tint.is_transparent();

        const auto dst = resolve_destination(content);

        if (drawable) {
            // Only `fill` can go outside of the content box.
            const bool clip = m_scale_mode == image_scale_mode::fill;
            if (clip) {
                auto scope = ctx.ui_renderer().push_scissor_rect(content);

                if (m_kind == kind::sdf) {
                    ctx.ui_renderer().sdf(dst, m_tex, m_rect, m_sdf_pad_size).fill_color(m_tint).draw();
                } else {
                    ctx.ui_renderer().quad(dst).sprite(dst, m_tex, m_rect).fill_color(m_tint).draw();
                }
            } else {
                if (m_kind == kind::sdf) {
                    ctx.ui_renderer().sdf(dst, m_tex, m_rect, m_sdf_pad_size).fill_color(m_tint).draw();
                } else {
                    ctx.ui_renderer().quad(dst).sprite(dst, m_tex, m_rect).fill_color(m_tint).draw();
                }
            }
        }

        widget::draw(ctx, state);

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            ctx.overlay().header("Image view").ln().label("Kind:").val_enum(m_kind == kind::image ? "image" : (m_kind == kind::sdf ? "sdf" : "none")).ln().label("Rect:").val_pos({m_rect.x, m_rect.y}).text("; ").val_size({m_rect.z, m_rect.w}).ln().label("Scale mode:").val_enum(to_string(m_scale_mode)).ln().label("Aspoect:").val(source_aspect()).ln().label("DST:").val(dst).text("; ").val_size(dst.size()).ln(2);
        }
    }

} // namespace tavros::ui
