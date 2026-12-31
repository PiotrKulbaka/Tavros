#pragma once

#include <tavros/ui/widgets/widget.hpp>

#include <algorithm>
#include <vector>

namespace tavros::ui
{

    inline geometry::aabb2 intersect_rects(const geometry::aabb2& a, const geometry::aabb2& b) noexcept
    {
        const math::vec2 min(std::max(a.min.x, b.min.x), std::max(a.min.y, b.min.y));
        const math::vec2 max(std::min(a.max.x, b.max.x), std::min(a.max.y, b.max.y));
        return {min, max};
    }

    /**
     * @brief The single definition of the order of the widgets, used by drawing and by hit tests.
     *
     * @details Visits every visible widget: a subtree first, then the overlays found in it, so they
     *          lie above it. The final order is this order, stably sorted by layer.
     *          An overlay is not clipped by its parent, only by the window (the bounds of the root).
     */
    template<class State>
    class tree_walker
    {
    public:
        /**
         * @param child_area `geometry::aabb2(const widget&)`, the area that clips the children.
         * @param visit      `State(widget&, State inherited, const geometry::aabb2& clip, uint32 layer)`,
         *                   returns the state inherited by the children.
         */
        template<class ChildArea, class Visit>
        void walk(widget& root, State state, const ChildArea& child_area, Visit&& visit)
        {
            m_stack.clear();
            if (!root.is_visible()) {
                return;
            }
            m_window = root.bounds();
            walk_group(root, state, 0, child_area, visit);
        }

    private:
        struct pending
        {
            widget* node;
            State   state;
            uint32  layer;
        };

        template<class ChildArea, class Visit>
        void walk_group(widget& node, State state, uint32 layer, const ChildArea& child_area, Visit& visit)
        {
            const auto first = m_stack.size();
            walk_node(node, state, m_window, layer, child_area, visit);
            const auto last = m_stack.size();

            for (auto i = first; i < last; ++i) {
                const auto next = m_stack[i]; // A copy: the vector grows in the recursion
                walk_group(*next.node, next.state, next.layer, child_area, visit);
            }

            m_stack.erase(m_stack.begin() + static_cast<std::ptrdiff_t>(first), m_stack.end());
        }

        template<class ChildArea, class Visit>
        void walk_node(widget& node, State state, geometry::aabb2 clip, uint32 layer, const ChildArea& child_area, Visit& visit)
        {
            const State child_state = visit(node, state, clip, layer);
            const auto  children_clip = clip.intersection(child_area(node));

            for (auto& child : node.children()) {
                if (!child.is_visible()) {
                    continue;
                }
                if (child.in_layout()) {
                    walk_node(child, child_state, children_clip, layer, child_area, visit);
                } else {
                    m_stack.push_back({&child, child_state, std::max(layer, child.overlay().layer)});
                }
            }
        }

    private:
        core::vector<pending> m_stack;
        geometry::aabb2       m_window;
    };

} // namespace tavros::ui
