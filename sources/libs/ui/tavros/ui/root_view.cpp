#include <tavros/ui/root_view.hpp>

#include <tavros/core/logger/logger.hpp>
#include <tavros/core/debug/assert.hpp>
#include <tavros/core/debug/unreachable.hpp>

namespace
{
    tavros::core::logger logger("root_view");

    template<class Test, class Func>
    void traverse_preorder(tavros::ui::view* node, Test&& test, Func&& func)
    {
        if (!node) {
            return;
        }

        if (!test(node)) {
            return;
        }

        func(node);
        for (auto child = node->first_child(); child; child = child->next()) {
            traverse_preorder(child, std::forward<Test>(test), std::forward<Func>(func));
        }
    }
} // namespace

namespace tavros::ui
{

    root_view::root_view(core::shared_ptr<renderer::render_system> rs)
        : m_rs(std::move(rs))
        , m_ctx(m_rs)
    {
    }

    root_view::~root_view() noexcept
    {
    }

    void root_view::resolve()
    {
        if (!m_root) {
            return;
        }

        traverse_preorder(m_root, [&](auto* n) { return n->is_enabled(); }, [&](auto* n) { n->resolve(m_ctx); });
    }

    void root_view::process_input(input::event_args_queue_view events) noexcept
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
            }

            m_input_router.process_input_event(m_root, e);

            // Force debug view
            if (e.type == input::event_type::key_up && e.key == input::keyboard_key::k_F2) {
                m_ctx.debug_info().debug_draw = !m_ctx.debug_info().debug_draw;
            }
        }
    }

    void root_view::layout(geometry::aabb2 bounds) noexcept
    {
        if (!m_root) {
            return;
        }
        m_root->set_size(bounds.size());
        m_root->set_max_size(bounds.size());
        m_root->arrange(bounds);
    }

    void root_view::update(float dt) noexcept
    {
        if (!m_root) {
            return;
        }
        m_root->update(dt);
    }

    void root_view::draw()
    {
        if (!m_root) {
            return;
        }

        m_root->draw(m_ctx);
        m_rs->add_data(renderer::fd_ui_draw_data{std::move(m_ctx.ui_renderer().take())});
    }

} // namespace tavros::ui
