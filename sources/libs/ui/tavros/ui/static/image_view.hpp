#pragma once

#include <tavros/ui/widget.hpp>
#include <tavros/renderer/rhi/handle.hpp>

namespace tavros::ui
{

    /// How the image is fitted into the content box.
    enum class image_scale_mode : uint8
    {
        scale, ///< Stretch to the content box, aspect ratio is ignored.
        fit,   ///< Keep the aspect ratio, the whole image is visible (empty bands are possible).
        fill,  ///< Keep the aspect ratio, the content box is fully covered (the excess is clipped).
    };

    /**
     * @brief Shows a part of a texture or a tinted SDF icon.
     *
     * @details The source rectangle is passed to the renderer as is, in pixels of the texture.
     *          The natural size of the view is a square (k_default_size), it does not depend
     *          on the texture. The aspect ratio for `fit` and `fill` is taken from the source
     *          rectangle, for the whole texture (no rectangle) it is 1:1.
     */
    class image_view : public widget
    {
    public:
        explicit image_view(core::string_view name) noexcept;
        ~image_view() noexcept override = default;

        /// @brief Shows the whole texture.
        void set_image(renderer::rhi::texture_handle tex) noexcept;

        /// @brief Shows a rectangle of the texture, in pixels.
        void set_image(renderer::rhi::texture_handle tex, math::vec2 pos, math::vec2 size) noexcept;

        /// @brief Shows an SDF icon, rectangle of the atlas in pixels.
        void set_sdf_icon(renderer::rhi::texture_handle tex, math::vec2 pos, math::vec2 size, float sdf_pad_size = 1.0f) noexcept;

        /// @brief Removes the content.
        void clear() noexcept;

        void             set_scale_mode(image_scale_mode mode) noexcept;
        image_scale_mode scale_mode() const noexcept;

        /// @brief Color of the SDF icon, or the multiplier of the image.
        void          set_tint(math::color32 color) noexcept;
        math::color32 tint() const noexcept;

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    protected:
        math::vec2 measure_content(ui_context& ctx, math::vec2 content_avail) noexcept override;

    private:
        enum class kind : uint8
        {
            none,
            image,
            sdf
        };

        /// Width / height of the source, 1 if there is no rectangle.
        float source_aspect() const noexcept;

        /// Destination rectangle inside the content box (may be bigger than it in `fill`).
        aabb2 resolve_destination(const aabb2& content) const noexcept;

    private:
        kind                          m_kind;
        renderer::rhi::texture_handle m_tex;
        math::vec4                    m_rect; // pixels, passed to the renderer as is
        bool                          m_has_rect;
        float                         m_sdf_pad_size;
        image_scale_mode              m_scale_mode;
        math::color32                 m_tint;
    };

} // namespace tavros::ui
