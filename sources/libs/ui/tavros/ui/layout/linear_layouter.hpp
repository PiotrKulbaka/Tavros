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
        explicit linear_layouter(content_flow flow = content_flow::top_to_bottom, float spacing = 0.0f, arrangement_strategy arrangement = arrangement_strategy::start) noexcept
            : m_flow(flow)
            , m_arrangement(arrangement)
            , m_spacing(spacing)
        {
        }

        void set_spacing(float spacing) noexcept
        {
            m_spacing = spacing;
        }

        float spacing() const noexcept
        {
            return m_spacing;
        }

        void set_content_flow(content_flow flow) noexcept
        {
            m_flow = flow;
        }

        content_flow flow() const noexcept
        {
            return m_flow;
        }

        void set_arrangement_strategy(arrangement_strategy strategy) noexcept
        {
            m_arrangement = strategy;
        }

        arrangement_strategy arrangment() const noexcept
        {
            return m_arrangement;
        }

        math::vec2 measure(widget& parent, math::vec2 available_size) noexcept override
        {
            switch (m_flow) {
            case content_flow::left_to_right:
                return measure_horizontal(parent.children(), available_size, m_spacing);
            case content_flow::right_to_left:
                return measure_horizontal(parent.children_reversed(), available_size, m_spacing);
            case content_flow::top_to_bottom:
                return measure_vertical(parent.children(), available_size, m_spacing);
            case content_flow::bottom_to_top:
                return measure_vertical(parent.children_reversed(), available_size, m_spacing);
            default:
                TAV_UNREACHABLE();
            }
        }

        math::vec2 arrange(widget& parent, aabb2 content_bounds) noexcept override
        {
            switch (m_flow) {
            case content_flow::left_to_right:
                return arrange_horizontal(parent.children(), content_bounds, m_spacing, m_arrangement);
            case content_flow::right_to_left:
                return arrange_horizontal(parent.children_reversed(), content_bounds, m_spacing, m_arrangement);
            case content_flow::top_to_bottom:
                return arrange_vertical(parent.children(), content_bounds, m_spacing, m_arrangement);
            case content_flow::bottom_to_top:
                return arrange_vertical(parent.children_reversed(), content_bounds, m_spacing, m_arrangement);
            default:
                TAV_UNREACHABLE();
            }
        }

    private:
        content_flow         m_flow;
        arrangement_strategy m_arrangement;
        float                m_spacing;
    };

} // namespace tavros::ui
