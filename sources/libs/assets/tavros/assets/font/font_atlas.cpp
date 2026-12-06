#include <tavros/assets/font/font_atlas.hpp>

#include <tavros/core/math.hpp>
#include <tavros/core/math/bitops.hpp>
#include <tavros/core/logger/logger.hpp>

#include <stb/stb_rect_pack.h>

#include <algorithm>
#include <cmath>

namespace
{
    tavros::core::logger logger("font_atlas");

    /// Empty pixels between glyphs and along the atlas edges
    constexpr int32 k_gap = 1;

    constexpr uint32 k_min_side = 64;
    constexpr uint32 k_max_side = 16384;

    /// The area of the glyph bitmap inside a packed rectangle
    tavros::assets::font_atlas::atlas_rect_t to_entry(const stbrp_rect& r) noexcept
    {
        return {
            static_cast<uint16>(r.x + k_gap),
            static_cast<uint16>(r.y + k_gap),
            static_cast<uint16>(r.w - k_gap),
            static_cast<uint16>(r.h - k_gap),
        };
    }
} // namespace

namespace tavros::assets
{

    struct font_atlas::layout_t
    {
        /// One per glyph: fonts in m_fonts order, glyphs of a font in index order.
        /// A rectangle includes the gap at its left and top sides
        core::vector<stbrp_rect> rects;

        uint32 width = 0;
        uint32 height = 0;
    };

    bool font_atlas::register_font(const font* fnt)
    {
        if (fnt == nullptr || find_slot(fnt) != nullptr) {
            return false;
        }

        m_fonts.push_back({fnt, 0, 0});
        m_need_to_recreate = true;

        return true;
    }

    bool font_atlas::unreg_font(const font* fnt) noexcept
    {
        for (auto& slot : m_fonts) {
            if (slot.fnt == fnt) {
                slot = m_fonts.back();
                m_fonts.pop_back();
                m_need_to_recreate = true;
                return true;
            }
        }

        return false;
    }

    bool font_atlas::need_to_recreate_atlas() const noexcept
    {
        return m_need_to_recreate;
    }

    image font_atlas::invalidate_old_and_bake_new_atlas(float glyph_scale_pix, float glyph_sdf_pad_pix)
    {
        // Reset even on failure: there is no point in retrying with the same set of fonts
        m_need_to_recreate = false;

        if (m_fonts.empty()) {
            m_entries.clear();
            ::logger.error("Atlas is empty");
            return {};
        }

        auto layout = measure_glyphs(glyph_scale_pix, glyph_sdf_pad_pix);

        if (!pack_glyphs(layout)) {
            ::logger.error("The atlas size is too big");
            return {};
        }

        auto atlas = render_glyphs(layout, glyph_scale_pix, glyph_sdf_pad_pix);

        // Nothing has been changed up to this point
        commit_entries(layout);
        m_sdf_padding_pix = glyph_sdf_pad_pix; // static_cast<float>(math::ceil(glyph_sdf_pad_pix)) / glyph_scale_pix;
        m_sdf_scale_pix = glyph_scale_pix;

        return atlas;
    }

    core::buffer_view<const font_atlas::atlas_rect_t> font_atlas::entries(const font* fnt) const noexcept
    {
        const auto* slot = find_slot(fnt);
        if (slot == nullptr || slot->count == 0) {
            return {};
        }

        return core::buffer_view<const atlas_rect_t>(m_entries.data() + slot->first, slot->count);
    }

    float font_atlas::sdf_padding_pixels() const noexcept
    {
        return m_sdf_padding_pix;
    }

    float font_atlas::sdf_scale_pixels() const noexcept
    {
        return m_sdf_scale_pix;
    }

    const font_atlas::font_slot_t* font_atlas::find_slot(const font* fnt) const noexcept
    {
        // There are only a few fonts, a linear search is enough
        for (const auto& slot : m_fonts) {
            if (slot.fnt == fnt) {
                return &slot;
            }
        }

        return nullptr;
    }

    font_atlas::layout_t font_atlas::measure_glyphs(float glyph_scale_pix, float glyph_sdf_pad_pix) const
    {
        size_t total_glyphs = 0;
        for (const auto& slot : m_fonts) {
            total_glyphs += slot.fnt->glyph_count();
        }

        layout_t layout;
        layout.rects.reserve(total_glyphs);

        for (const auto& slot : m_fonts) {
            const auto num_glyphs = slot.fnt->glyph_count();

            for (font::glyph_index idx = 0; idx < num_glyphs; ++idx) {
                const auto size = slot.fnt->glyph_bitmap_size(idx, glyph_scale_pix, glyph_sdf_pad_pix);

                stbrp_rect rect{};
                rect.w = static_cast<stbrp_coord>(size.width + k_gap);
                rect.h = static_cast<stbrp_coord>(size.height + k_gap);
                layout.rects.push_back(rect);
            }
        }

        return layout;
    }


    bool font_atlas::pack_glyphs(layout_t& layout)
    {
        // The atlas can't be smaller than the total area of the rectangles
        uint64 area = 0;
        for (const auto& r : layout.rects) {
            area += static_cast<uint64>(r.w) * static_cast<uint64>(r.h);
        }

        const auto min_side = static_cast<uint64>(std::sqrt(static_cast<double>(area)));
        auto       side = std::max(k_min_side, static_cast<uint32>(math::ceil_power_of_two(min_side)));

        stbrp_context            ctx;
        core::vector<stbrp_node> nodes;

        for (; side <= k_max_side; side *= 2) {
            // The right and bottom edges are reserved for the gap
            const int32 usable = static_cast<int32>(side) - k_gap;

            nodes.resize(static_cast<size_t>(usable));
            stbrp_init_target(&ctx, usable, usable, nodes.data(), usable);

            if (!stbrp_pack_rects(&ctx, layout.rects.data(), static_cast<int32>(layout.rects.size()))) {
                continue; // try a larger size
            }

            // Cut off the unused height
            uint32 bottom = 0;
            for (const auto& r : layout.rects) {
                bottom = std::max(bottom, static_cast<uint32>(r.y + r.h));
            }

            layout.width = side;
            layout.height = static_cast<uint32>(math::ceil_power_of_two(static_cast<uint64>(bottom + k_gap)));
            return true;
        }

        return false;
    }

    image font_atlas::render_glyphs(const layout_t& layout, float glyph_scale_pix, float glyph_sdf_pad_pix) const
    {
        const uint32 stride = layout.width;
        const auto   atlas_size = static_cast<size_t>(layout.width) * static_cast<size_t>(layout.height);

        core::dynamic_buffer<uint8> pixels(atlas_size, 0);

        size_t rect_idx = 0;
        for (const auto& slot : m_fonts) {
            const auto num_glyphs = slot.fnt->glyph_count();

            for (font::glyph_index idx = 0; idx < num_glyphs; ++idx) {
                const auto entry = to_entry(layout.rects[rect_idx++]);

                // Nothing to draw (a space, for example)
                if (entry.width == 0 || entry.height == 0) {
                    continue;
                }

                const auto offset = static_cast<size_t>(entry.top) * static_cast<size_t>(stride) + static_cast<size_t>(entry.left);
                const auto dst = core::buffer_view<uint8>(pixels.data() + offset, atlas_size - offset);

                slot.fnt->bake_glyph_bitmap(idx, glyph_scale_pix, glyph_sdf_pad_pix, dst, stride);
            }
        }

        return image(pixels, layout.width, layout.height, image::pixel_format::r8, stride);
    }

    void font_atlas::commit_entries(const layout_t& layout)
    {
        m_entries.clear();
        m_entries.reserve(layout.rects.size());
        for (const auto& r : layout.rects) {
            m_entries.push_back(to_entry(r));
        }

        uint32 first = 0;
        for (auto& slot : m_fonts) {
            slot.first = first;
            slot.count = slot.fnt->glyph_count();
            first += slot.count;
        }
    }

} // namespace tavros::assets
