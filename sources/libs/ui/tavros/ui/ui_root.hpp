#pragma once

#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/base.hpp>
#include <tavros/ui/widget.hpp>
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

        ~ui_root() noexcept;

        /// @brief Sets the root widget, the tree is not owned.
        void set_root(widget* root) noexcept;

        void set_debug_overlay(bool enabled) noexcept
        {
            m_debug_overlay = enabled;
        }

        void set_dpi(float dpi) noexcept
        {
            m_ctx.set_dpi(dpi);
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

        widget* m_root = nullptr;
        bool    m_is_active = false; // Whether the application is active (receiving input)
        bool    m_is_mouse_over_window = false;

        geometry::aabb2 m_bounds{}; // Rectangle of the last layout()
        bool            m_has_bounds = false;

        widget* m_debug_hovered = nullptr;
        widget* m_debug_overlay_target = nullptr;
        bool    m_debug_overlay = false;

        ui_context m_ctx;

        input_router m_input_router;
    };

} // namespace tavros::ui
