#pragma once

#include <tavros/ui/widget.hpp>

#include <algorithm>
#include <utility>

namespace tavros::ui
{

    namespace detail
    {

        /// Offset of an item inside the free space of the cross axis
        inline float align_offset(h_alignment align, float avail, float size) noexcept
        {
            switch (align) {
            case h_alignment::stretch:
                [[fallthrough]];
            case h_alignment::left:
                return 0.0f;
            case h_alignment::center:
                return (avail - size) * 0.5f;
            case h_alignment::right:
                return avail - size;
            }
            return 0.0f;
        }

        /// Offset of an item inside the free space of the cross axis
        inline float align_offset(v_alignment align, float avail, float size) noexcept
        {
            switch (align) {
            case v_alignment::stretch:
                [[fallthrough]];
            case v_alignment::top:
                return 0.0f;
            case v_alignment::center:
                return (avail - size) * 0.5f;
            case v_alignment::bottom:
                return avail - size;
            }
            return 0.0f;
        }

        /// Items can be widgets (children()) or pointers to widgets (an array of the fields of a widget)
        inline widget& deref(widget& w) noexcept
        {
            return w;
        }

        /// Items can be widgets (children()) or pointers to widgets (an array of the fields of a widget)
        inline widget& deref(widget* w) noexcept
        {
            return *w;
        }

        /// An invisible widget takes no place in the layout. A disabled one does, it is only not interactive.
        inline bool takes_part(const widget& w) noexcept
        {
            return w.is_visible();
        }

        inline math::vec2 non_negative(math::vec2 v) noexcept
        {
            return math::vec2(std::max(v.x, 0.0f), std::max(v.y, 0.0f));
        }

        template<bool Horizontal, class Items>
        math::vec2 measure_stack(Items&& items, ui_context& ctx, math::vec2 content_avail) noexcept
        {
            math::vec2 total{};

            for (auto&& item : items) {
                widget& child = deref(item);
                if (!takes_part(child)) {
                    continue;
                }

                // The margin is a part of the size the item asks for, it is not offered to the item
                const auto margin = child.margin().size();
                const auto desired = child.measure(ctx, non_negative(content_avail - margin)) + margin;

                if constexpr (Horizontal) {
                    total.x += desired.x;
                    total.y = std::max(total.y, desired.y);
                } else {
                    total.x = std::max(total.x, desired.x);
                    total.y += desired.y;
                }
            }

            return total;
        }

        template<bool Horizontal, class Items>
        math::vec2 arrange_stack(Items&& items, geometry::aabb2 content_box) noexcept
        {
            const float start = Horizontal ? content_box.left : content_box.top;

            float cursor = start;
            float cross_extent = 0.0f;

            for (auto&& item : items) {
                widget& child = deref(item);
                if (!takes_part(child)) {
                    continue;
                }

                const auto margin = child.margin();
                const auto desired = child.desired_size() + margin.size();

                geometry::aabb2 child_bounds;
                float           cross_size;

                if constexpr (Horizontal) {
                    // main axis = horizontal, cross axis = vertical -> vertical_alignment
                    const float cross_avail = content_box.height();
                    cross_size = (child.vertical_alignment() == v_alignment::stretch)
                                   ? cross_avail
                                   : std::min(desired.y, cross_avail);
                    const float cross_offset = align_offset(child.vertical_alignment(), cross_avail, cross_size);

                    child_bounds = {
                        cursor,
                        content_box.top + cross_offset,
                        cursor + desired.x,
                        content_box.top + cross_offset + cross_size
                    };
                    cursor += desired.x;
                } else {
                    // main axis = vertical, cross axis = horizontal -> horizontal_alignment
                    const float cross_avail = content_box.width();
                    cross_size = (child.horizontal_alignment() == h_alignment::stretch)
                                   ? cross_avail
                                   : std::min(desired.x, cross_avail);
                    const float cross_offset = align_offset(child.horizontal_alignment(), cross_avail, cross_size);

                    child_bounds = {
                        content_box.left + cross_offset,
                        cursor,
                        content_box.left + cross_offset + cross_size,
                        cursor + desired.y
                    };
                    cursor += desired.y;
                }

                cross_extent = std::max(cross_extent, cross_size);
                child.arrange(child_bounds.shrinked(margin));
            }

            const float main_extent = cursor - start;
            return Horizontal ? math::vec2(main_extent, cross_extent) : math::vec2(cross_extent, main_extent);
        }

    } // namespace detail

    /**
     * @brief First pass: measures items placed in a row, one after another from left to right.
     *
     * @param items Range of `widget&` (for example `children()`) or `widget*` (an array of the fields of a widget).
     * @param content_avail Space offered to the content (border and padding already subtracted).
     * @return Size that the items need, margins included. The owner adds its border and padding.
     *
     * @note Invisible items are skipped. The gaps between the items are made by their margins.
     */
    template<class Items>
    math::vec2 measure_horizontal(Items&& items, ui_context& ctx, math::vec2 content_avail) noexcept
    {
        return detail::measure_stack<true>(std::forward<Items>(items), ctx, content_avail);
    }

    /// @brief First pass: measures items placed in a column, one after another from top to bottom. See measure_horizontal().
    template<class Items>
    math::vec2 measure_vertical(Items&& items, ui_context& ctx, math::vec2 content_avail) noexcept
    {
        return detail::measure_stack<false>(std::forward<Items>(items), ctx, content_avail);
    }

    /**
     * @brief Second pass: arranges items in a row, from left to right.
     *
     * @param items Range of `widget&` or `widget*`.
     * @param content_box Content box of the owner in UI/screen space, the items start at its left edge.
     * @return Size of the area that the arranged items really occupy, margins included.
     *
     * @note The items are aligned across the row by their vertical_alignment().
     */
    template<class Items>
    math::vec2 arrange_horizontal(Items&& items, geometry::aabb2 content_box) noexcept
    {
        return detail::arrange_stack<true>(std::forward<Items>(items), content_box);
    }

    /**
     * @brief Second pass: arranges items in a column, from top to bottom.
     *
     * @param items Range of `widget&` or `widget*`.
     * @param content_box Content box of the owner in UI/screen space, the items start at its top edge.
     * @return Size of the area that the arranged items really occupy, margins included.
     *
     * @note The items are aligned across the column by their horizontal_alignment().
     */
    template<class Items>
    math::vec2 arrange_vertical(Items&& items, geometry::aabb2 content_box) noexcept
    {
        return detail::arrange_stack<false>(std::forward<Items>(items), content_box);
    }

} // namespace tavros::ui
