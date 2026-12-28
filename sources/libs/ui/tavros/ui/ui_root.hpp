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

        void set_scale(float scale) noexcept;

        void set_accent(accent_type a) noexcept
        {
            m_accent = a;
        }

        void set_semantic(semantic_type s) noexcept
        {
            m_semantic = s;
        }

        void set_unprocessed_event_listener(unprocessed_events_handler listener) noexcept
        {
            m_unprocessed_events_handler = std::move(listener);
        }

        widget& root() noexcept;

        void process_input(input::event_args_queue_view events);

        /**
         * @brief Lays out the tree in the given rectangle (the size of the window).
         * @details Cheap if nothing changed: the passes skip the subtrees that are valid.
         *          The rectangle is stored, draw() uses it if the layout was invalidated later.
         */
        void layout(geometry::aabb2 bounds) noexcept;

        void draw(float dt);

    private:
        void draw_r(widget* node, visual_state state);

        visual_state get_initial_state() const noexcept;

        void unprocessed_event(const input::event_args& e) const;

    private:
        core::shared_ptr<renderer::render_system> m_rs;

        widget m_root;
        bool   m_is_active = false; // Whether the application is active (receiving input)
        bool   m_is_mouse_over_window = false;

        accent_type   m_accent = accent_type::secondary;
        semantic_type m_semantic = semantic_type::neutral;

        geometry::aabb2 m_bounds{}; // Rectangle of the last layout()

        widget* m_debug_hovered = nullptr;
        widget* m_debug_overlay_target = nullptr;
        bool    m_debug_overlay = false;
        float   m_scale = 1.0f;

        ui_context m_ctx;

        input_router m_input_router;

        unprocessed_events_handler m_unprocessed_events_handler;
    };

} // namespace tavros::ui
