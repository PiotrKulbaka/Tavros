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

    void ui_root::set_scale(float scale) noexcept
    {
        m_scale = scale;
    }

    widget& ui_root::root() noexcept
    {
        return m_root;
    }

    void ui_root::process_input(input::event_args_queue_view events)
    {
        for (const auto& ce : events) {
            auto e = ce;
            e.vec /= m_scale;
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
                        m_ctx.overlay().set_position(m_ctx.mouse_pos());
                    }
                }
            }
        }
    }

    void ui_root::layout(geometry::aabb2 bounds) noexcept
    {
        m_bounds = geometry::aabb2(bounds.min / m_scale, bounds.max / m_scale);
        m_ctx.set_ui_bounds(m_bounds);

        // The setters invalidate the layout only if the value has changed
        m_root.set_size(m_bounds.size());
        m_root.set_max_size(m_bounds.size());

        // Measure first: in arrange() the layouters read the desired sizes of the children
        m_root.measure(m_ctx, m_bounds.size());
        m_root.arrange(m_bounds);
    }

    void ui_root::draw(float dt)
    {
        m_ctx.set_delta_time(dt);
        m_ctx.update_font_atlas();

        // The hit test for the debug overlay is done only while the debug draw is on
        m_debug_hovered = nullptr;
        visual_state initial_state = get_initial_state(); // visual_state_flags::secondary | visual_state_flags::success;
        if (m_debug_overlay) {
            if (m_is_mouse_over_window && m_is_active) {
                m_debug_hovered = find_deepest_in_pos(&m_root, m_input_router.mouse_pos());
            }
            initial_state |= visual_state_flags::debug_draw;
        }

        m_ctx.set_mouse_pos(m_input_router.mouse_pos());
        m_ctx.ui_renderer().set_scale(m_scale);

        draw_r(&m_root, initial_state);

        if (m_debug_overlay) {
            m_ctx.overlay().draw_and_reset();
        }

        m_rs->add_data(renderer::fd_ui_draw_data{std::move(m_ctx.ui_renderer().take())});
    }

    visual_state ui_root::get_initial_state() const noexcept
    {
        visual_state state;

        switch (m_accent) {
        case accent_type::inherit:
            break;
        case accent_type::primary:
            state = state | visual_state_flags::primary;
            break;
        case accent_type::secondary:
            state = state | visual_state_flags::secondary;
            break;
        case accent_type::ghost:
            state = state | visual_state_flags::ghost;
            break;
        }

        switch (m_semantic) {
        case semantic_type::inherit:
            break;
        case semantic_type::neutral:
            state = state | visual_state_flags::neutral;
            break;
        case semantic_type::success:
            state = state | visual_state_flags::success;
            break;
        case semantic_type::warning:
            state = state | visual_state_flags::warning;
            break;
        case semantic_type::danger:
            state = state | visual_state_flags::danger;
            break;
        }

        return state;
    }

    void ui_root::unprocessed_event(const input::event_args& e) const
    {
        if (m_unprocessed_events_handler) {
            m_unprocessed_events_handler(e);
        }
    }

    void ui_root::draw_r(widget* node, visual_state inherited_state)
    {
        if (!node->is_visible()) {
            return;
        }

        if (node == m_input_router.hovered()) {
            inherited_state = inherited_state | visual_state_flags::hovered;
        }
        if (node == m_input_router.captured()) {
            inherited_state = inherited_state | visual_state_flags::pressed;
        }
        if (node == m_input_router.keyboard_focus()) {
            inherited_state = inherited_state | visual_state_flags::focused;
        } else {
            inherited_state = inherited_state & ~visual_state_flags::focused;
        }
        if (!node->is_enabled()) {
            inherited_state = inherited_state | visual_state_flags::disabled;
        }

        inherited_state = apply_accent(inherited_state, node->accent());
        inherited_state = apply_semantic(inherited_state, node->semantic());

        // Only this widget gets debug_hovered and debug_show_info, the children do not inherit them
        auto this_node_state = inherited_state;
        if (node == m_debug_hovered) {
            this_node_state = this_node_state | visual_state_flags::debug_hovered;
        }
        if (node == m_debug_overlay_target) {
            this_node_state = this_node_state | visual_state_flags::debug_show_info;
        }

        node->draw(m_ctx, this_node_state);

        auto g = m_ctx.ui_renderer().push_scissor_rect(node->bounds());
        for (auto& child : node->children()) {
            draw_r(&child, inherited_state);
        }
    }

} // namespace tavros::ui
