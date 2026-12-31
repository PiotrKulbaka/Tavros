#pragma once

#include <tavros/ui/widgets/widget.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace tavros::ui
{

    namespace detail
    {

        inline float align_offset(alignment align, float avail, float size) noexcept
        {
            switch (align) {
            case alignment::stretch:
                [[fallthrough]];
            case alignment::start:
                return 0.0f;
            case alignment::center:
                return (avail - size) * 0.5f;
            case alignment::end:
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

        inline math::vec2 non_negative(math::vec2 v) noexcept
        {
            return math::vec2(std::max(v.x, 0.0f), std::max(v.y, 0.0f));
        }

        template<bool Horizontal, class Items>
        math::vec2 measure_stack(Items&& items, math::vec2 content_avail, float spacing) noexcept
        {
            math::vec2 total{};
            float      gap = 0.0f;

            for (auto&& item : items) {
                widget& child = deref(item);
                if (!child.in_layout()) {
                    continue;
                }

                // The margin is a part of the size the item asks for, it is not offered to the item
                const auto margin = child.margin().size();
                const auto desired = child.measure(non_negative(content_avail - margin)) + margin;

                if constexpr (Horizontal) {
                    total.x += gap + desired.x;
                    total.y = std::max(total.y, desired.y);
                } else {
                    total.x = std::max(total.x, desired.x);
                    total.y += gap + desired.y;
                }
                gap = spacing;
            }

            return total;
        }

        /// Where the free space of the main axis goes
        struct distribution
        {
            float offset = 0.0f; // before the first item
            float gap = 0.0f;    // between adjacent items, on top of the spacing
        };

        /// If there is no free space (the items overflow), every strategy behaves as start
        inline distribution distribute(arrangement_strategy arrangement, float free_space, std::size_t count) noexcept
        {
            if (count == 0 || free_space <= 0.0f) {
                return {};
            }

            const float n = static_cast<float>(count);
            switch (arrangement) {
            case arrangement_strategy::start:
                return {};
            case arrangement_strategy::center:
                return {free_space * 0.5f, 0.0f};
            case arrangement_strategy::end:
                return {free_space, 0.0f};
            case arrangement_strategy::space_between:
                return {0.0f, count > 1 ? free_space / (n - 1.0f) : 0.0f};
            case arrangement_strategy::space_around: {
                const float gap = free_space / n;
                return {gap * 0.5f, gap};
            }
            case arrangement_strategy::space_evenly: {
                const float gap = free_space / (n + 1.0f);
                return {gap, gap};
            }
            }
            return {};
        }

        template<bool Horizontal, class Items>
        math::vec2 arrange_stack(Items&& items, geometry::aabb2 content_box, float spacing, arrangement_strategy arrangement) noexcept
        {
            // The free space is known only after all items are summed up
            float       used = 0.0f;
            std::size_t count = 0;

            for (auto&& item : items) {
                widget& child = deref(item);
                if (!child.in_layout()) {
                    continue;
                }

                const auto outer = child.desired_size() + child.margin().size();
                used += (count > 0 ? spacing : 0.0f) + (Horizontal ? outer.x : outer.y);
                ++count;
            }

            const float main_avail = Horizontal ? content_box.width() : content_box.height();
            const auto  dist = distribute(arrangement, main_avail - used, count);
            const float start = (Horizontal ? content_box.left : content_box.top) + dist.offset;

            float cursor = start;
            float cross_extent = 0.0f;
            float gap = 0.0f;

            for (auto&& item : items) {
                widget& child = deref(item);
                if (!child.in_layout()) {
                    continue;
                }

                const auto margin = child.margin();
                const auto desired = child.desired_size() + margin.size();

                cursor += gap;
                gap = spacing + dist.gap;

                geometry::aabb2 child_bounds;
                float           cross_size;

                if constexpr (Horizontal) {
                    // main axis = horizontal, cross axis = vertical -> vertical_alignment
                    const float cross_avail = content_box.height();
                    cross_size = (child.vertical_alignment() == alignment::stretch)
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
                    cross_size = (child.horizontal_alignment() == alignment::stretch)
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
     * @param spacing Gap between adjacent items, added to their margins.
     * @return Size that the items need, margins and spacing included. The owner adds its border and padding.
     *
     * @note Invisible items are skipped and get no spacing.
     */
    template<class Items>
    math::vec2 measure_horizontal(Items&& items, math::vec2 content_avail, float spacing) noexcept
    {
        return detail::measure_stack<true>(std::forward<Items>(items), content_avail, spacing);
    }

    /// @brief First pass: measures items placed in a column, one after another from top to bottom. See measure_horizontal().
    template<class Items>
    math::vec2 measure_vertical(Items&& items, math::vec2 content_avail, float spacing) noexcept
    {
        return detail::measure_stack<false>(std::forward<Items>(items), content_avail, spacing);
    }

    /**
     * @brief Second pass: arranges items in a row, from left to right.
     *
     * @param items Range of `widget&` or `widget*`.
     * @param content_box Content box of the owner in UI/screen space, the items start at its left edge.
     * @param spacing Gap between adjacent items, must match the one used in measure.
     * @param arrangement How the free space of the row is distributed. Ignored if the items overflow.
     * @return Size from the start of the first item to the end of the last one, margins and gaps included.
     *
     * @note The items are aligned across the row by their vertical_alignment().
     */
    template<class Items>
    math::vec2 arrange_horizontal(Items&& items, geometry::aabb2 content_box, float spacing, arrangement_strategy arrangement) noexcept
    {
        return detail::arrange_stack<true>(std::forward<Items>(items), content_box, spacing, arrangement);
    }

    /**
     * @brief Second pass: arranges items in a column, from top to bottom.
     *
     * @param items Range of `widget&` or `widget*`.
     * @param content_box Content box of the owner in UI/screen space, the items start at its top edge.
     * @param spacing Gap between adjacent items, must match the one used in measure.
     * @param arrangement How the free space of the column is distributed. Ignored if the items overflow.
     * @return Size from the start of the first item to the end of the last one, margins and gaps included.
     *
     * @note The items are aligned across the column by their horizontal_alignment().
     */
    template<class Items>
    math::vec2 arrange_vertical(Items&& items, geometry::aabb2 content_box, float spacing, arrangement_strategy arrangement) noexcept
    {
        return detail::arrange_stack<false>(std::forward<Items>(items), content_box, spacing, arrangement);
    }

} // namespace tavros::ui
