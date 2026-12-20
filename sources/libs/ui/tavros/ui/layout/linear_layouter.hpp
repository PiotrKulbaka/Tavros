#pragma once

#include <tavros/ui/layout/layouter.hpp>
#include <tavros/ui/layout/layout_utils.hpp>

namespace tavros::ui
{

    /**
     * @brief Places the children one after another along one axis.
     *
     * @details The gaps between the children are made by their margins. Invisible children are skipped.
     *          The children are aligned across the axis by their own horizontal or vertical alignment.
     */
    class linear_layouter final : public basic_layouter
    {
    public:
        explicit linear_layouter(content_orient orient = content_orient::vertical) noexcept
            : m_orient(orient)
        {
        }

        /// @brief Sets the axis: horizontal is a row from left to right, vertical is a column from top to bottom.
        void set_orientation(content_orient orient) noexcept
        {
            m_orient = orient;
        }

        /// @brief Returns the axis of the layout.
        content_orient orientation() const noexcept
        {
            return m_orient;
        }

        math::vec2 measure(widget& parent, ui_context& ctx, math::vec2 available_size) noexcept override
        {
            if (m_orient == content_orient::horizontal) {
                return measure_horizontal(parent.children(), ctx, available_size);
            }
            return measure_vertical(parent.children(), ctx, available_size);
        }

        math::vec2 arrange(widget& parent, aabb2 content_bounds) noexcept override
        {
            if (m_orient == content_orient::horizontal) {
                return arrange_horizontal(parent.children(), content_bounds);
            }
            return arrange_vertical(parent.children(), content_bounds);
        }

    private:
        content_orient m_orient;
    };

} // namespace tavros::ui
