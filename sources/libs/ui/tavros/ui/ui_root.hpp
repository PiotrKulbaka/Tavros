#pragma once

#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/base.hpp>
#include <tavros/ui/static/panel.hpp>
#include <tavros/ui/input/input_router.hpp>

namespace tavros::ui
{

    /**
     * @brief Drives a tree of widgets: the input, the layout and the drawing.
     *
     * @details The widgets only do simple technical work on themselves. The order of the passes
     *          is decided here:
     *          1. process_input(): the handlers can change the widgets and invalidate the layout,
     *          2. layout(): measure(), then arrange(), always in this order,
     *          3. draw(): the tree is walked from the root to the leaves.
     */
    class ui_root : core::noncopyable
    {
    public:
        ui_root(core::shared_ptr<renderer::render_system> rs);
        ~ui_root() noexcept = default;

        void set_debug_overlay(bool enabled) noexcept
        {
            m_debug_overlay = enabled;
        }

        void set_scale(float scale) noexcept
        {
            m_scale = scale;
        }

        widget& root() noexcept
        {
            return m_root;
        }

        void process_input(input::event_args_queue_view events) noexcept;

        /**
         * @brief Lays out the tree in the given rectangle (the size of the window).
         * @details Cheap if nothing changed: the passes skip the subtrees that are valid.
         *          The rectangle is stored, draw() uses it if the layout was invalidated later.
         */
        void layout(geometry::aabb2 bounds) noexcept;

        void draw(float dt);

    private:
        /// @brief Runs measure(), then arrange() from the root for the stored rectangle.
        void update_layout() noexcept;

        void draw_r(widget* node, core::flags<visual_state> state);

    private:
        core::shared_ptr<renderer::render_system> m_rs;

        panel m_root;
        bool  m_is_active = false; // Whether the application is active (receiving input)
        bool  m_is_mouse_over_window = false;

        geometry::aabb2 m_bounds{}; // Rectangle of the last layout()

        widget* m_debug_hovered = nullptr;
        widget* m_debug_overlay_target = nullptr;
        bool    m_debug_overlay = false;
        float   m_scale = 1.0f;

        ui_context m_ctx;

        input_router m_input_router;
    };

} // namespace tavros::ui
