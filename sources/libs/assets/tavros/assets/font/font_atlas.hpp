#pragma once

#include <tavros/core/types.hpp>
#include <tavros/core/noncopyable.hpp>
#include <tavros/core/containers/vector.hpp>
#include <tavros/core/containers/fixed_vector.hpp>
#include <tavros/core/containers/typed_vectors.hpp>

#include <tavros/assets/image/image.hpp>
#include <tavros/assets/font/font.hpp>

namespace tavros::assets
{

    /**
     * @brief Font atlas builder and storage manager.
     *
     * Collects multiple fonts and packs the bitmaps of all their glyphs into a single
     * 8-bit SDF image. The atlas owns the placement of every glyph: fonts know nothing
     * about it, so the same font can be registered in several atlases.
     *
     * A rebuild is required after the set of registered fonts changes.
     */
    class font_atlas
    {
    public:
        /// @brief Rectangle of a glyph in the atlas, in pixels.
        struct atlas_rect_t
        {
            uint16 left = 0;
            uint16 top = 0;
            uint16 width = 0;
            uint16 height = 0;
        };

    public:
        /**
         * @brief Constructs an empty atlas.
         */
        font_atlas() noexcept = default;

        /**
         * @brief Destroys the atlas.
         */
        ~font_atlas() noexcept = default;

        /**
         * @brief Registers a font to be included in the atlas.
         *
         * The atlas does not own the font: it must be unregistered before it is destroyed.
         *
         * @param fnt Font instance to register.
         * @return False if the font is null or already registered.
         */
        bool register_font(const font* fnt);

        /**
         * @brief Removes a font from the atlas.
         *
         * Entries of the other fonts stay valid.
         *
         * @return False if the font is not registered.
         */
        bool unreg_font(const font* fnt) noexcept;

        /**
         * @brief Checks whether the set of fonts has changed since the last bake.
         */
        bool need_to_recreate_atlas() const noexcept;

        /**
         * @brief Rebuilds the atlas for all registered fonts.
         *
         * On success the entries of all fonts are replaced. On failure the previous
         * entries are kept, so they still match the previously baked image.
         *
         * @param glyph_scale_pix   Glyph size in pixels used during baking.
         * @param glyph_sdf_pad_pix Amount of SDF padding around each glyph, in pixels.
         * @return The baked atlas, or an empty image on failure.
         */
        image invalidate_old_and_bake_new_atlas(float glyph_scale_pix, float glyph_sdf_pad_pix);

        /**
         * @brief Returns the glyph rectangles of a font, indexed by font::glyph_index.
         *
         * The view is valid until the next bake.
         *
         * @return Empty view if the font is not registered or not baked yet.
         */
        core::buffer_view<const atlas_rect_t> entries(const font* fnt) const noexcept;

        /**
         * @brief SDF padding around the glyphs of the baked atlas, in pixels.
         */
        float sdf_padding_pixels() const noexcept;

        /**
         * @brief SDF scale for each glyph in the baked atlas, in pixels.
         */
        float sdf_scale_pixels() const noexcept;

    private:
        struct font_slot_t
        {
            const font* fnt;
            uint32      first;
            uint32      count;
        };

        /// Intermediate data of a bake, defined in the .cpp
        struct layout_t;

        const font_slot_t* find_slot(const font* fnt) const noexcept;

        // Bake stages, in the order of execution

        /// 1. One rectangle per glyph of every registered font
        layout_t measure_glyphs(float glyph_scale_pix, float glyph_sdf_pad_pix) const;

        /// 2. Places the rectangles and chooses the atlas size
        static bool pack_glyphs(layout_t& layout);

        /// 3. Renders the glyph bitmaps into a new image
        image render_glyphs(const layout_t& layout, float glyph_scale_pix, float glyph_sdf_pad_pix) const;

        /// 4. Makes the new placement visible through entries()
        void commit_entries(const layout_t& layout);

    private:
        core::vector<font_slot_t>  m_fonts;
        core::vector<atlas_rect_t> m_entries;
        float                      m_sdf_padding_pix = 0.0f;
        float                      m_sdf_scale_pix = 0.0f;
        bool                       m_need_to_recreate = false;
    };

} // namespace tavros::assets
