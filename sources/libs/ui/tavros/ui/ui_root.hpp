#pragma once

#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/widgets/structural/panel.hpp>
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
        using unprocessed_events_handler = std::function<void(const input::event_args&)>;

        ui_root(core::shared_ptr<renderer::render_system> rs);
        ~ui_root() noexcept = default;

        widget& root() noexcept;

        void set_unprocessed_event_listener(unprocessed_events_handler listener) noexcept
        {
            m_unprocessed_events_handler = std::move(listener);
        }


        void process_input(input::event_args_queue_view events, float ui_scale);

        void process_frame(geometry::aabb2 frame_bounds, float dt);

    private:
        void layout(geometry::aabb2 bounds) noexcept;

        void draw();

        void draw_r(widget& node, visual_state state);

        void unprocessed_event(const input::event_args& e) const;

    private:
        core::shared_ptr<renderer::render_system> m_rs;

        widget m_root;
        bool   m_is_active = false; // Whether the application is active (receiving input)
        bool   m_is_mouse_over_window = false;

        widget* m_debug_hovered = nullptr;
        widget* m_debug_overlay_target = nullptr;
        bool    m_debug_overlay = false;
        float   m_dt = 0.0f;
        float   m_ui_scale = 1.0f;

        ui_context m_ctx;

        input_router m_input_router;

        unprocessed_events_handler m_unprocessed_events_handler;
    };

} // namespace tavros::ui
