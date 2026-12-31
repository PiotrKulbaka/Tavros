#pragma once

#include <tavros/ui/widgets/input/scroll_bar.hpp>
#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/widgets/display/label.hpp>

namespace tavros::ui
{

    /// @brief Window of a scroll_view: along the scrolled axes its children get their full size.
    class scroll_viewport : public widget
    {
    public:
        void set_axes(bool x, bool y) noexcept;

        bool scrolls_x() const noexcept;
        bool scrolls_y() const noexcept;

        /// @brief Size of the content without the padding. Valid after measure().
        math::vec2 content_size() const noexcept;

    protected:
        aabb2 children_area() const noexcept override;

    private:
        bool m_x = false;
        bool m_y = true;
    };

    enum class scroll_bar_policy
    {
        automatic, // Shown if the content does not fit
        always,
        never,     // Hidden, the wheel still scrolls
    };

    /// @brief Panel with a scrollable content widget and two scroll bars around it.
    class scroll_view : public panel
    {
    public:
        scroll_view();
        ~scroll_view() noexcept = default;

        /// @brief The widget to put the children and the layouter into.
        widget&       content() noexcept;
        const widget& content() const noexcept;

        scroll_bar&       h_scroll() noexcept;
        const scroll_bar& h_scroll() const noexcept;

        scroll_bar&       v_scroll() noexcept;
        const scroll_bar& v_scroll() const noexcept;

        void              set_placeholder(core::string_view utf8);
        core::string_view placeholder() const noexcept;

        label&       placeholder_label() noexcept;
        const label& placeholder_label() const noexcept;

        void set_axes(bool x, bool y) noexcept;
        void set_bar_policy(orientation_axis orient, scroll_bar_policy policy) noexcept;
        void set_bar_thickness(float thickness) noexcept;

        /// @brief Scrolls to the offset, clamped to the content. Returns false if nothing changed.
        bool scroll_to(math::vec2 offset) noexcept;
        bool scroll_to_view(aabb2 bounds) noexcept;

        void on_update(update_context& ctx) override;
        void on_draw(draw_context& ctx, visual_state state) const override;
        bool supports(widget_capability capability) const noexcept override;
        bool on_mouse_wheel(const mouse_wheel_event_args& e) override;

    private:
        class view_layouter;

        struct bars
        {
            bool vertical = false;
            bool horizontal = false;
        };

        bars       resolve_bars(math::vec2 size) const noexcept;
        math::vec2 reserved(bars b) const noexcept;
        math::vec2 clamp_offset(math::vec2 offset, math::vec2 view) const noexcept;
        void       sync_bars() noexcept;

    private:
        label             m_placeholder;
        scroll_viewport   m_content;
        scroll_bar        m_vbar;
        scroll_bar        m_hbar;
        scroll_bar_policy m_vpolicy = scroll_bar_policy::automatic;
        scroll_bar_policy m_hpolicy = scroll_bar_policy::automatic;
        bars              m_bars; // Result of the last layout
    };

} // namespace tavros::ui
