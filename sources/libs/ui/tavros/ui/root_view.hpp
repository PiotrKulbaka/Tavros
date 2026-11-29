#pragma once

#include <tavros/renderer/render_system.hpp>
#include <tavros/ui/base.hpp>
#include <tavros/ui/view.hpp>
#include <tavros/ui/input/input_router.hpp>

namespace tavros::ui
{

    class root_view : core::noncopyable
    {
    public:
        root_view(core::shared_ptr<renderer::render_system> rs);

        ~root_view() noexcept;

        void set_root(view* root) noexcept
        {
            m_root = root;
        }

        void set_dpi(float dpi) noexcept
        {
            m_ctx.set_dpi(dpi);
        }

        void process_input(input::event_args_queue_view events) noexcept;

        void resolve();

        void layout(geometry::aabb2 bounds) noexcept;

        void update(float dt) noexcept;

        void draw();

    private:
        core::shared_ptr<renderer::render_system> m_rs;

        view* m_root = nullptr;    // Always created automatically
        bool  m_is_active = false; // Whether the application is active (receiving input)

        ui_context m_ctx;

        input_router m_input_router;
    };

} // namespace tavros::ui
