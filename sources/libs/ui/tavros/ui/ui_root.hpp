#pragma once

#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/input/input_router.hpp>
#include <tavros/ui/tree_walker.hpp>

namespace tavros::ui
{

    /**
     * @brief Drives a tree of widgets: the input, the layout and the drawing.
     *
     * @details The widgets only do simple technical work on themselves. The order of the passes
     *          is decided here:
     *          1. process_input(): the handlers can change the widgets and invalidate the layout,
     *          2. layout(): measure(), then arrange(), then the overlays are arranged,
     *          3. draw(): the tree is collected into a flat list, sorted by layer and drawn.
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
        struct draw_item
        {
            widget*         node = nullptr;
            visual_state    state;
            geometry::aabb2 clip; // Area the widget is allowed to draw in
            uint32          layer = 0;
        };

        void layout(geometry::aabb2 bounds) noexcept;

        void arrange_overlays(widget& node) noexcept;

        void draw();

        // The topmost widget of the draw list under `pos`
        widget* find_in_draw_list(math::vec2 pos) const noexcept;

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

        void collect();

        geometry::aabb2           m_ui_rect;    // The whole window in ui coordinates
        core::vector<draw_item>   m_draw_items; // Rebuilt every frame, keeps its capacity
        tree_walker<visual_state> m_walker;
    };

} // namespace tavros::ui
