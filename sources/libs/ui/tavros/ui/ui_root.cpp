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

        /// Seconds of hovering before visual_state::debug_show_info is passed to the widget.
        constexpr float k_debug_info_delay = 2.5f;
    } // namespace

    ui_root::ui_root(core::shared_ptr<renderer::render_system> rs)
        : m_rs(std::move(rs))
        , m_ctx(m_rs)
    {
    }

    ui_root::~ui_root() noexcept
    {
    }

    void ui_root::set_root(widget* root) noexcept
    {
        m_root = root;
        if (m_root) {
            m_root->invalidate_layout();
        }
    }

    void ui_root::process_input(input::event_args_queue_view events) noexcept
    {
        for (const auto& e : events) {
            if (e.type == input::event_type::activate) {
                m_is_active = true;
            }
            if (!m_is_active) {
                continue;
            }
            if (e.type == input::event_type::deactivate) {
                m_is_active = false;
            } else if (e.type == input::event_type::mouse_leave) {
                m_is_mouse_over_window = false;
            } else if (e.type == input::event_type::mouse_enter) {
                m_is_mouse_over_window = true;
            }

            m_input_router.process_input_event(m_root, e);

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
        m_bounds = bounds;
        m_has_bounds = true;
        m_ctx.set_ui_bounds(bounds);
        update_layout();
    }

    void ui_root::draw(float dt)
    {
        if (!m_root) {
            return;
        }

        m_ctx.set_delta_time(dt);
        m_ctx.update_font_atlas();

        // The hit test for the debug overlay is done only while the debug draw is on
        m_debug_hovered = nullptr;
        core::flags<visual_state> initial_state;
        if (m_debug_overlay) {
            if (m_is_mouse_over_window && m_is_active) {
                m_debug_hovered = find_deepest_in_pos(m_root, m_input_router.mouse_pos());
            }
            initial_state |= visual_state::debug_draw;
        }

        m_ctx.set_mouse_pos(m_input_router.mouse_pos());

        draw_r(m_root, initial_state);

        if (m_debug_overlay) {
            m_ctx.overlay().draw_and_reset();
        }

        m_rs->add_data(renderer::fd_ui_draw_data{std::move(m_ctx.ui_renderer().take())});
    }

    void ui_root::update_layout() noexcept
    {
        if (!m_root || !m_has_bounds) {
            return;
        }

        // The setters invalidate the layout only if the value has changed
        m_root->set_size(m_bounds.size());
        m_root->set_max_size(m_bounds.size());

        // Measure first: in arrange() the layouters read the desired sizes of the children
        m_root->measure(m_ctx, m_bounds.size());
        m_root->arrange(m_bounds);
    }

    void ui_root::draw_r(widget* node, core::flags<visual_state> inherited_state)
    {
        if (!node->is_visible()) {
            return;
        }

        if (node == m_input_router.hovered()) {
            inherited_state = inherited_state | visual_state::hovered;
        }
        if (node == m_input_router.captured()) {
            inherited_state = inherited_state | visual_state::pressed;
        }
        if (node == m_input_router.keyboard_focus()) {
            inherited_state = inherited_state | visual_state::focused;
        } else {
            inherited_state = inherited_state & ~visual_state::focused;
        }
        if (!node->is_enabled()) {
            inherited_state = inherited_state | visual_state::disabled;
        }

        // Only this widget gets debug_hovered and debug_show_info, the children do not inherit them
        auto this_node_state = inherited_state;
        if (node == m_debug_hovered) {
            this_node_state = this_node_state | visual_state::debug_hovered;
        }
        if (node == m_debug_overlay_target) {
            this_node_state = this_node_state | visual_state::debug_show_info;
        }

        node->draw(m_ctx, this_node_state);

        for (auto& child : node->children()) {
            draw_r(&child, inherited_state);
        }
    }

} // namespace tavros::ui
