#include <tavros/ui/ui_root.hpp>

#include <algorithm>

namespace tavros::ui
{

    namespace
    {
        bool is_empty(const geometry::aabb2& r) noexcept
        {
            return r.max.x <= r.min.x || r.max.y <= r.min.y;
        }

        visual_state apply_accent(visual_state s, accent_type a) noexcept
        {
            visual_state_flags bit = visual_state_flags::none;
            switch (a) {
            case accent_type::inherit:
                return s;
            case accent_type::primary:
                bit = visual_state_flags::primary;
                break;
            case accent_type::secondary:
                bit = visual_state_flags::secondary;
                break;
            case accent_type::ghost:
                bit = visual_state_flags::ghost;
                break;
            }
            return (s & ~k_accent_mask) | bit;
        }

        visual_state apply_semantic(visual_state s, semantic_type t) noexcept
        {
            visual_state_flags bit = visual_state_flags::none;
            switch (t) {
            case semantic_type::inherit:
                return s;
            case semantic_type::neutral:
                bit = visual_state_flags::neutral;
                break;
            case semantic_type::success:
                bit = visual_state_flags::success;
                break;
            case semantic_type::warning:
                bit = visual_state_flags::warning;
                break;
            case semantic_type::danger:
                bit = visual_state_flags::danger;
                break;
            }
            return (s & ~k_semantic_mask) | bit;
        }
    } // namespace

    ui_root::ui_root(core::shared_ptr<renderer::render_system> rs)
        : m_rs(std::move(rs))
        , m_ctx(m_rs)
    {
    }

    widget& ui_root::root() noexcept
    {
        return m_root;
    }

    void ui_root::process_frame(geometry::aabb2 frame_bounds, float dt)
    {
        m_dt = dt;
        m_ctx.set_delta_time(dt);
        m_ctx.draw_ctx().renderer().set_scale(m_ui_scale);
        m_root.update(m_ctx.update_ctx());
        layout(geometry::aabb2(frame_bounds.min / m_ui_scale, frame_bounds.max / m_ui_scale));
        draw();
    }

    void ui_root::process_input(input::event_args_queue_view events, float ui_scale)
    {
        TAV_ASSERT(ui_scale > 0.01f);

        m_ui_scale = ui_scale;
        const auto inv = 1.0f / m_ui_scale;

        for (const auto& ce : events) {
            auto e = ce;
            e.vec *= inv;
            if (e.type == input::event_type::activate) {
                m_is_active = true;
            }
            if (!m_is_active) {
                unprocessed_event(ce);
                continue;
            }
            if (e.type == input::event_type::deactivate) {
                m_is_active = false;
            } else if (e.type == input::event_type::mouse_leave) {
                m_is_mouse_over_window = false;
            } else if (e.type == input::event_type::mouse_enter) {
                m_is_mouse_over_window = true;
            }

            if (!m_input_router.process_input_event(&m_root, e)) {
                unprocessed_event(ce);
            }

            // Force debug view
            if (e.type == input::event_type::key_up && e.key == input::keyboard_key::k_F2) {
                m_debug_overlay = !m_debug_overlay;
                if (!m_debug_overlay) {
                    m_debug_overlay_target = nullptr;
                }
            } else if (e.type == input::event_type::key_up && e.key == input::keyboard_key::k_lalt) {
                if (m_debug_overlay) {
                    if (!m_debug_hovered || m_debug_hovered == m_debug_overlay_target) {
                        m_debug_overlay_target = nullptr;
                    } else {
                        m_debug_overlay_target = m_debug_hovered;
                        m_ctx.draw_ctx().overlay().set_position(m_ctx.mouse_pos());
                    }
                }
            }
        }
    }

    void ui_root::layout(geometry::aabb2 bounds) noexcept
    {
        const auto size = bounds.size();

        m_ui_rect = bounds;
        m_ctx.set_ui_bounds(bounds);

        // The setters invalidate the layout only if the value has changed
        m_root.set_size(size);
        m_root.set_max_size(size);

        // Measure first: in arrange() the layouters read the desired sizes of the children
        m_root.measure(size);
        m_root.arrange(bounds);

        // The overlays are placed relative to the bounds of the parents, so they go last
        arrange_overlays(m_root);
    }

    void ui_root::arrange_overlays(widget& node) noexcept
    {
        for (auto& child : node.children()) {
            if (!child.is_visible()) {
                continue;
            }
            if (child.is_overlay()) {
                child.arrange_overlay(m_ui_rect);
            }
            // A parent is always arranged before the overlays nested in it
            arrange_overlays(child);
        }
    }

    void ui_root::draw()
    {
        m_ctx.update_font_atlas();

        m_ctx.set_mouse_pos(m_input_router.mouse_pos());

        // 1. Collect
        collect();

        // 2. Sort, the order of the tree is kept inside a layer
        const auto by_layer = [](const draw_item& a, const draw_item& b) {
            return a.layer < b.layer;
        };
        if (!std::is_sorted(m_draw_items.begin(), m_draw_items.end(), by_layer)) {
            std::stable_sort(m_draw_items.begin(), m_draw_items.end(), by_layer);
        }

        // The hit test for the debug overlay is done only while the debug draw is on
        m_debug_hovered = nullptr;
        if (m_debug_overlay && m_is_mouse_over_window && m_is_active) {
            m_debug_hovered = find_in_draw_list(m_input_router.mouse_pos());
        }

        // 3. Draw
        auto& dctx = m_ctx.draw_ctx();
        for (const auto& item : m_draw_items) {
            TAV_ASSERT(item.node != nullptr);

            auto state = item.state;
            if (item.node == m_debug_hovered) {
                state = state | visual_state_flags::debug_hovered;
            }
            if (item.node == m_debug_overlay_target) {
                state = state | visual_state_flags::debug_show_info;
            }

            auto scissor = dctx.renderer().push_scissor_rect(item.clip);
            item.node->on_draw(dctx, state);
        }

        if (m_debug_overlay) {
            m_ctx.draw_ctx().overlay().draw_and_reset(m_ctx.draw_ctx());
        }

        m_rs->add_data(renderer::fd_ui_draw_data{std::move(m_ctx.draw_ctx().renderer().take())});
    }

    void ui_root::unprocessed_event(const input::event_args& e) const
    {
        if (m_unprocessed_events_handler) {
            m_unprocessed_events_handler(e);
        }
    }

    void ui_root::collect()
    {
        m_draw_items.clear();

        visual_state initial_state = visual_state();
        if (m_debug_overlay) {
            initial_state |= visual_state_flags::debug_draw;
        }

        const auto children_area = [](const widget& w) {
            return w.bounds();
        };

        m_walker.walk(m_root, initial_state, children_area, [&](widget& node, visual_state state, const geometry::aabb2& clip, uint32 layer) {
            const auto* p = &node;
            if (p == m_input_router.hovered()) {
                state = state | visual_state_flags::hovered;
            }
            if (p == m_input_router.captured()) {
                state = state | visual_state_flags::pressed;
            }
            if (p == m_input_router.keyboard_focus()) {
                state = state | visual_state_flags::focused;
            } else {
                state = state & ~visual_state_flags::focused;
            }
            if (!node.is_enabled()) {
                state = state | visual_state_flags::disabled;
            }

            state = apply_accent(state, node.accent());
            state = apply_semantic(state, node.semantic());

            // Nothing of the widget is seen: skip its draw, but not its subtree
            if (!is_empty(intersect_rects(clip, node.bounds()))) {
                m_draw_items.push_back({&node, state, clip, layer});
            }
            return node.resolve_visual_state(state);
        });
    }

    widget* ui_root::find_in_draw_list(math::vec2 pos) const noexcept
    {
        // From the end: the last drawn widget is the topmost one
        for (auto it = m_draw_items.rbegin(); it != m_draw_items.rend(); ++it) {
            if (it->clip.contains_point(pos) && it->node->hit_test(pos)) {
                return it->node;
            }
        }
        return nullptr;
    }

} // namespace tavros::ui
