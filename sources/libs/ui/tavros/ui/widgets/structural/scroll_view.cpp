#include <tavros/ui/widgets/structural/scroll_view.hpp>

#include <tavros/ui/layout/layouter.hpp>

namespace tavros::ui
{

    namespace
    {
        constexpr float k_scroll_view_wheel_step = 0.4f;
    } // namespace

    // ---------------- scroll_viewport ----------------

    void scroll_viewport::set_axes(bool x, bool y) noexcept
    {
        m_x = x;
        m_y = y;
        invalidate_layout();
    }

    bool scroll_viewport::scrolls_x() const noexcept
    {
        return m_x;
    }

    bool scroll_viewport::scrolls_y() const noexcept
    {
        return m_y;
    }

    math::vec2 scroll_viewport::content_size() const noexcept
    {
        return math::max(desired_size() - padding().size(), math::vec2(0.0f));
    }

    aabb2 scroll_viewport::children_area() const noexcept
    {
        auto       area = widget::children_area(); // already shifted by the offset
        const auto full = content_size();
        auto       size = area.size();

        if (m_x) {
            size.x = std::max(size.x, full.x);
        }
        if (m_y) {
            size.y = std::max(size.y, full.y);
        }

        area.max = area.min + size;
        return area;
    }

    // ---------------- layouter ----------------

    class scroll_view::view_layouter final : public basic_layouter
    {
    public:
        explicit view_layouter(scroll_view& view) noexcept
            : m_view(view)
        {
        }

        math::vec2 measure(widget&, math::vec2 avail) noexcept override
        {
            auto&      v = m_view;
            const auto measure_with = [&](bars b) {
                auto space = math::max(avail - v.reserved(b), math::vec2(0.0f));
                // Unlimited space along the scrolled axes: the content takes as much as it needs
                if (v.m_content.scrolls_x()) {
                    space.x = k_max_ui_size;
                }
                if (v.m_content.scrolls_y()) {
                    space.y = k_max_ui_size;
                }
                v.m_content.measure(space);
            };

            // The previous bars are the first guess, usually one pass is enough
            const auto guess = v.m_bars;
            measure_with(guess);

            v.m_bars = v.resolve_bars(avail);
            if (v.m_bars.vertical != guess.vertical || v.m_bars.horizontal != guess.horizontal) {
                measure_with(v.m_bars);
            }

            return math::min(v.m_content.desired_size() + v.reserved(v.m_bars), avail);
        }

        math::vec2 arrange(widget&, aabb2 area) noexcept override
        {
            auto& v = m_view;

            // The final size can differ from the one offered in measure()
            v.m_bars = v.resolve_bars(area.size());

            const auto size = math::max(area.size() - v.reserved(v.m_bars), math::vec2(0.0f));
            const auto corner = area.min + size;

            // The content or the window could change: keep the offset in range before placing the children
            const auto view = size - v.m_content.padding().size();
            v.m_content.set_content_offset(v.clamp_offset(v.m_content.content_offset(), view));
            v.m_content.arrange({area.min, corner});

            // A hidden bar gets an empty rectangle. set_visible() would invalidate the layout from inside of it
            if (v.m_bars.vertical) {
                v.m_vbar.arrange({{corner.x, area.min.y}, {area.max.x, corner.y}});
            } else {
                v.m_vbar.arrange({corner, corner});
            }

            if (v.m_bars.horizontal) {
                v.m_hbar.arrange({{area.min.x, corner.y}, {corner.x, area.max.y}});
            } else {
                v.m_hbar.arrange({corner, corner});
            }

            v.sync_bars();

            return area.size();
        }

    private:
        scroll_view& m_view;
    };

    // ---------------- scroll_view ----------------

    scroll_view::scroll_view()
        : m_vbar(orientation_axis::vertical)
        , m_hbar(orientation_axis::horizontal)
    {
        add_child(&m_content, &m_vbar, &m_hbar);

        set_layouter(core::make_unique<view_layouter>(*this));

        m_vbar.set_scroll_handler([this](float value) {
            auto offset = m_content.content_offset();
            offset.y = value;
            scroll_to(offset);
        });
        m_hbar.set_scroll_handler([this](float value) {
            auto offset = m_content.content_offset();
            offset.x = value;
            scroll_to(offset);
        });
    }

    widget& scroll_view::content() noexcept
    {
        return m_content;
    }

    void scroll_view::set_axes(bool x, bool y) noexcept
    {
        m_content.set_axes(x, y);
    }

    void scroll_view::set_bar_policy(orientation_axis orient, scroll_bar_policy policy) noexcept
    {
        (orient == orientation_axis::horizontal ? m_hpolicy : m_vpolicy) = policy;
        invalidate_layout();
    }

    void scroll_view::set_bar_thickness(float thickness) noexcept
    {
        m_vbar.set_thickness(thickness);
        m_hbar.set_thickness(thickness);
    }

    bool scroll_view::scroll_to(math::vec2 offset) noexcept
    {
        offset = clamp_offset(offset, m_content.content_box().size());
        if (offset.almost_equal(m_content.content_offset())) {
            return false;
        }
        m_content.set_content_offset(offset);
        sync_bars();
        return true;
    }

    void scroll_view::on_update(update_context&)
    {
        sync_bars();
    }

    void scroll_view::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);
    }

    bool scroll_view::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::wheel || panel::supports(capability);
    }

    bool scroll_view::on_mouse_wheel(const mouse_wheel_event_args& e)
    {
        auto offset = m_content.content_offset();
        offset.y -= e.wheel_delta.y * k_scroll_view_wheel_step;
        return scroll_to(offset);
    }

    scroll_view::bars scroll_view::resolve_bars(math::vec2 size) const noexcept
    {
        constexpr float k_eps = 0.5f;

        const auto content = m_content.desired_size();
        const bool auto_v = m_content.scrolls_y() && m_vpolicy == scroll_bar_policy::automatic;
        const bool auto_h = m_content.scrolls_x() && m_hpolicy == scroll_bar_policy::automatic;

        bars b;
        b.vertical = m_vpolicy == scroll_bar_policy::always || (auto_v && content.y > size.y + k_eps);
        b.horizontal = m_hpolicy == scroll_bar_policy::always
                    || (auto_h && content.x > size.x - reserved(b).x + k_eps);

        // The horizontal bar takes height: the vertical one can become necessary
        if (!b.vertical && b.horizontal && auto_v) {
            b.vertical = content.y > size.y - m_hbar.thickness() + k_eps;
        }
        return b;
    }

    math::vec2 scroll_view::reserved(bars b) const noexcept
    {
        return {b.vertical ? m_vbar.thickness() : 0.0f, b.horizontal ? m_hbar.thickness() : 0.0f};
    }

    math::vec2 scroll_view::clamp_offset(math::vec2 offset, math::vec2 view) const noexcept
    {
        auto max = math::max(m_content.content_size() - view, math::vec2(0.0f));
        if (!m_content.scrolls_x()) {
            max.x = 0.0f;
        }
        if (!m_content.scrolls_y()) {
            max.y = 0.0f;
        }
        return math::clamp(offset, math::vec2(0.0f), max);
    }

    void scroll_view::sync_bars() noexcept
    {
        const auto viewport = m_content.content_box().size();
        const auto content = m_content.content_size();
        const auto offset = m_content.content_offset();

        m_vbar.set_viewport_length(viewport.y);
        m_vbar.set_content_length(content.y);
        m_vbar.set_offset(offset.y);

        m_hbar.set_viewport_length(viewport.x);
        m_hbar.set_content_length(content.x);
        m_hbar.set_offset(offset.x);
    }

} // namespace tavros::ui
