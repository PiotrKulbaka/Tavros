#include <tavros/ui/ui_root.hpp>

namespace tavros::ui
{

    namespace
    {
        widget* find_deepest_in_pos(widget* node, math::vec2 pos) noexcept
        {
            if (!node || !node->is_visible() || !node->hit_test(pos)) {
                return nullptr;
            }

            widget* found = node;
            for (auto& child : node->children()) {
                if (widget* hit = find_deepest_in_pos(&child, pos)) {
                    found = hit; // the next child is drawn above
                }
            }
            return found;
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

        m_ctx.set_ui_bounds(bounds);

        // The setters invalidate the layout only if the value has changed
        m_root.set_size(size);
        m_root.set_max_size(size);

        // Measure first: in arrange() the layouters read the desired sizes of the children
        m_root.measure(size);
        m_root.arrange(bounds);
    }

    void ui_root::draw()
    {
        m_ctx.update_font_atlas();

        // The hit test for the debug overlay is done only while the debug draw is on
        m_debug_hovered = nullptr;
        visual_state initial_state = visual_state(); // visual_state_flags::secondary | visual_state_flags::success;
        if (m_debug_overlay) {
            if (m_is_mouse_over_window && m_is_active) {
                m_debug_hovered = find_deepest_in_pos(&m_root, m_input_router.mouse_pos());
            }
            initial_state |= visual_state_flags::debug_draw;
        }

        m_ctx.set_mouse_pos(m_input_router.mouse_pos());

        draw_r(m_root, initial_state);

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

    void ui_root::draw_r(widget& node, visual_state inherited_state)
    {
        if (!node.is_visible()) {
            return;
        }

        const auto* p = &node;
        if (p == m_input_router.hovered()) {
            inherited_state = inherited_state | visual_state_flags::hovered;
        }
        if (p == m_input_router.captured()) {
            inherited_state = inherited_state | visual_state_flags::pressed;
        }
        if (p == m_input_router.keyboard_focus()) {
            inherited_state = inherited_state | visual_state_flags::focused;
        } else {
            inherited_state = inherited_state & ~visual_state_flags::focused;
        }
        if (!node.is_enabled()) {
            inherited_state = inherited_state | visual_state_flags::disabled;
        }

        inherited_state = apply_accent(inherited_state, node.accent());
        inherited_state = apply_semantic(inherited_state, node.semantic());

        if (m_ctx.draw_ctx().renderer().has_draw_area()) {
            // Only this widget gets debug_hovered and debug_show_info, the children do not inherit them
            auto this_node_state = inherited_state;
            if (p == m_debug_hovered) {
                this_node_state = this_node_state | visual_state_flags::debug_hovered;
            }
            if (p == m_debug_overlay_target) {
                this_node_state = this_node_state | visual_state_flags::debug_show_info;
            }

            node.on_draw(m_ctx.draw_ctx(), this_node_state);
        }

        auto g = m_ctx.draw_ctx().renderer().push_scissor_rect(node.bounds());
        for (auto& child : node.children()) {
            draw_r(child, inherited_state);
        }
    }

} // namespace tavros::ui
