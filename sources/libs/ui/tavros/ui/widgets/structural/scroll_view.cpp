#include <tavros/ui/widgets/structural/scroll_view.hpp>

#include <tavros/ui/layout/layouter.hpp>
#include <tavros/ui/layout/layout_utils.hpp>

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
            const auto margin = v.m_content.margin().size();

            const auto measure_with = [&](bars b) {
                auto space = detail::non_negative(avail - v.reserved(b) - margin);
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

            auto desired = v.m_content.desired_size();
            if (!v.m_content.has_children()) {
                widget*    items[] = {&v.m_placeholder};
                const auto padding = v.m_content.padding().size();
                const auto space = detail::non_negative(avail - v.reserved(v.m_bars) - margin - padding);
                desired = math::max(desired, measure_vertical(items, space, 0.0f) + padding);
            }

            return math::min(desired + margin + v.reserved(v.m_bars), avail);
        }

        math::vec2 arrange(widget&, aabb2 area) noexcept override
        {
            auto& v = m_view;

            // The final size can differ from the one offered in measure()
            v.m_bars = v.resolve_bars(area.size());

            const auto size = detail::non_negative(area.size() - v.reserved(v.m_bars));
            const auto corner = area.min + size;
            const auto viewport = aabb2{area.min, corner}.shrinked(v.m_content.margin());

            // The content or the window could change: keep the offset in range before placing the children
            const auto view = detail::non_negative(viewport.size() - v.m_content.padding().size());
            v.m_content.set_content_offset(v.clamp_offset(v.m_content.content_offset(), view));
            v.m_content.arrange(viewport);

            if (!v.m_content.has_children()) {
                widget* items[] = {&v.m_placeholder};
                arrange_vertical(items, v.m_content.content_box(), 0.0f, arrangement_strategy::center);
            } else {
                v.m_placeholder.arrange({corner, corner});
            }

            // A hidden bar gets an empty rectangle. set_visible() would invalidate the layout from inside of it
            if (v.m_bars.vertical) {
                const aabb2 outer{{corner.x, area.min.y}, {area.max.x, corner.y}};
                v.m_vbar.arrange(outer.shrinked(v.m_vbar.margin()));
            } else {
                v.m_vbar.arrange({corner, corner});
            }

            if (v.m_bars.horizontal) {
                const aabb2 outer{{area.min.x, corner.y}, {corner.x, area.max.y}};
                v.m_hbar.arrange(outer.shrinked(v.m_hbar.margin()));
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
        add_child(&m_content, &m_vbar, &m_hbar, &m_placeholder);

        m_placeholder.set_text("No items");
        m_placeholder.set_font_color(k_placeholder_color);
        m_placeholder.set_horizontal_alignment(alignment::center);
        m_placeholder.set_vertical_alignment(alignment::center);

        set_layouter(core::make_unique<view_layouter>(*this));
        m_vbar.set_margin({2.0f, 0.0f, 0.0f, 0.0f});
        m_hbar.set_margin({0.0f, 2.0f, 0.0f, 0.0f});
        m_content.set_padding(2.0f);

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

    const widget& scroll_view::content() const noexcept
    {
        return m_content;
    }

    scroll_bar& scroll_view::h_scroll() noexcept
    {
        return m_hbar;
    }

    const scroll_bar& scroll_view::h_scroll() const noexcept
    {
        return m_hbar;
    }

    scroll_bar& scroll_view::v_scroll() noexcept
    {
        return m_vbar;
    }

    const scroll_bar& scroll_view::v_scroll() const noexcept
    {
        return m_vbar;
    }

    void scroll_view::set_placeholder(core::string_view utf8)
    {
        m_placeholder.set_text(utf8);
    }

    core::string_view scroll_view::placeholder() const noexcept
    {
        return m_placeholder.text();
    }

    label& scroll_view::placeholder_label() noexcept
    {
        return m_placeholder;
    }

    const label& scroll_view::placeholder_label() const noexcept
    {
        return m_placeholder;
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

    bool scroll_view::scroll_to_view(aabb2 bounds) noexcept
    {
        const auto view = m_content.content_box();

        const auto to_min = bounds.min - view.min;
        const auto to_max = bounds.max - view.max;

        const auto delta = [](float a, float b) {
            if (a < 0.0f && b < 0.0f) {
                return std::max(a, b);
            }
            if (a > 0.0f && b > 0.0f) {
                return std::min(a, b);
            }
            return 0.0f;
        };

        const math::vec2 shift(delta(to_min.x, to_max.x), delta(to_min.y, to_max.y));
        return scroll_to(m_content.content_offset() + shift);
    }

    void scroll_view::on_update(update_context&)
    {
        m_placeholder.set_visible(!content().has_children());
        sync_bars();
    }

    void scroll_view::on_draw(draw_context& ctx, visual_state state) const
    {
        panel::on_draw(ctx, state);
    }

    bool scroll_view::supports(widget_capability capability) const noexcept
    {
        return capability == widget_capability::wheel;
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

        const auto content = m_content.desired_size() + m_content.margin().size();
        const bool auto_v = m_content.scrolls_y() && m_vpolicy == scroll_bar_policy::automatic;
        const bool auto_h = m_content.scrolls_x() && m_hpolicy == scroll_bar_policy::automatic;

        bars b;
        b.vertical = m_vpolicy == scroll_bar_policy::always || (auto_v && content.y > size.y + k_eps);
        b.horizontal = m_hpolicy == scroll_bar_policy::always
                    || (auto_h && content.x > size.x - reserved(b).x + k_eps);

        // The horizontal bar takes height: the vertical one can become necessary
        if (!b.vertical && b.horizontal && auto_v) {
            b.vertical = content.y > size.y - reserved(b).y + k_eps;
        }
        return b;
    }

    math::vec2 scroll_view::reserved(bars b) const noexcept
    {
        return {
            b.vertical ? m_vbar.thickness() + m_vbar.margin().size().x : 0.0f,
            b.horizontal ? m_hbar.thickness() + m_hbar.margin().size().y : 0.0f
        };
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
