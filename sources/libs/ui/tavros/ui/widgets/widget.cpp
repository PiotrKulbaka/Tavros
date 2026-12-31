#include <tavros/ui/widgets/widget.hpp>

#include <tavros/ui/utils/to_string.hpp>

#include <cmath>
#include <utility>

namespace tavros::ui
{

    namespace
    {
        // Pixel snapping. px <= 0 means the pixel size is not known yet, values are kept as is.
        // 0.501 instead of 0.5: float noise near a half pixel must not round equal values differently

        float snap_round(float v, float px) noexcept
        {
            return px > 0.0f ? std::floor(v / px + 0.501f) * px : v;
        }

        // Up, so that a measured content never loses a part of a pixel
        float snap_up(float v, float px) noexcept
        {
            return px > 0.0f ? std::ceil(v / px - 0.001f) * px : v;
        }

        math::vec2 snap_round(math::vec2 v, float px) noexcept
        {
            return {snap_round(v.x, px), snap_round(v.y, px)};
        }

        math::vec2 snap_up(math::vec2 v, float px) noexcept
        {
            return {snap_up(v.x, px), snap_up(v.y, px)};
        }

        // Every edge separately: a shared edge of two neighbours stays shared
        aabb2 snap_edges(const aabb2& b, float px) noexcept
        {
            return {snap_round(b.min, px), snap_round(b.max, px)};
        }

        thickness4 snap_round(thickness4 t, float px) noexcept
        {
            t.left = snap_round(t.left, px);
            t.top = snap_round(t.top, px);
            t.right = snap_round(t.right, px);
            t.bottom = snap_round(t.bottom, px);
            return t;
        }

        void draw_debug_info(const widget& w, debug_overlay& overlay, visual_state state)
        {
            auto child_count = [](const widget* w) -> int32 {
                int32 i = 0;
                for (w = w->first_child(); w; w = w->next(), ++i)
                    ;
                return i;
            };

            auto before_count = [](const widget* w) -> int32 {
                int32 i = 0;
                for (w = w->prev(); w; w = w->prev(), ++i)
                    ;
                return i;
            };

            auto after_count = [](const widget* w) -> int32 {
                int32 i = 0;
                for (w = w->next(); w; w = w->next(), ++i)
                    ;
                return i;
            };

            // clang-format off
            overlay.header("Widget").ln()
                .label("Type:").val(typeid(w).name()).ln()
                .label("Name:").val_str(w.name()).ln()
                .label("Hierarchy info:")
                    .text("Is root:").val(w.parent() == nullptr)
                    .text("; Children:").val(child_count(&w))
                    .text("; Before:").val(before_count(&w))
                    .text("; After:").val(after_count(&w)).ln()
                .label("State:")
                    .text("Visible:").val(w.is_visible())
                    .text("; Enabled:").val(w.is_enabled())
                    .text("; Shown:").val(w.is_shown())
                    .text("; Active:").val(w.is_active()).ln()
                .label("Accent:").val_enum(to_string(w.accent())).ln()
                .label("Semantic:").val_enum(to_string(w.semantic())).ln();

            overlay.label("Visual state:");

            bool has_flags = false;
            auto write_flag = [&](visual_state flag, const char* name) {
                if (state.has_flag(flag)) {
                    if (has_flags) {
                        overlay.text(" | ");
                    }

                    overlay.val_flag(name);
                    has_flags = true;
                }
            };

            write_flag(visual_state_flags::focused, "focused");
            write_flag(visual_state_flags::selected, "selected");
            write_flag(visual_state_flags::hovered, "hovered");
            write_flag(visual_state_flags::pressed, "pressed");
            write_flag(visual_state_flags::disabled, "disabled");
            write_flag(visual_state_flags::primary, "primary");
            write_flag(visual_state_flags::secondary, "secondary");
            write_flag(visual_state_flags::ghost, "ghost");
            write_flag(visual_state_flags::neutral, "neutral");
            write_flag(visual_state_flags::success, "success");
            write_flag(visual_state_flags::warning, "warning");
            write_flag(visual_state_flags::danger, "danger");
            write_flag(visual_state_flags::control, "control");
            write_flag(visual_state_flags::container, "container");
            write_flag(visual_state_flags::field, "field");
            write_flag(visual_state_flags::fill, "fill");
            write_flag(visual_state_flags::overlay, "overlay");
            write_flag(visual_state_flags::item, "item");
            write_flag(visual_state_flags::round_background, "round_background");
            write_flag(visual_state_flags::no_border, "no_border");
            write_flag(visual_state_flags::no_background, "no_background");

            if (!has_flags) {
                overlay.text("none");
            }

            overlay.ln(2);

            overlay.header("Layout").ln()
                .label("H-align:").val(to_string(w.horizontal_alignment())).ln()
                .label("V-align:").val(to_string(w.vertical_alignment())).ln()
                .label("Layouter:").val(w.layouter() ? typeid(*w.layouter()).name() : "nullptr").ln(2);

            overlay.header("Geometry").ln()
                .label("Size:").text("Explicit: ").val_size(w.size()).text("; Measured: ").val_size(w.desired_size()).ln()
                .label("Content offset:").val_pos(w.content_offset()).ln()
                .label("Restrictions:").text("Min: ").val_size(w.min_size()).text("; Max: ").val_size(w.max_size()).ln()
                .label("Margin:").val(w.margin()).text("; Size: ").val_size(w.margin().size()).ln()
                .label("Padding:").val(w.padding()).text("; Size: ").val_size(w.padding().size()).ln()
                .label("Bounds:").val(w.bounds()).text("; Size: ").val_size(w.bounds().size()).ln()
                .label("Margin box:").val(w.margin_box()).text("; Size: ").val_size(w.margin_box().size()).ln()
                .label("Content box:").val(w.content_box()).text("; Size: ").val_size(w.content_box().size()).ln(2);
            // clang-format on
        }
    } // namespace

    widget::widget() noexcept
        : m_accent(accent_type::inherit)
        , m_semantic(semantic_type::inherit)
        , m_is_visible(true)
        , m_is_enabled(true)
        , m_h_align(alignment::start)
        , m_v_align(alignment::start)
        , m_size(0.0f, 0.0f)
        , m_min_size(0.0f, 0.0f)
        , m_max_size(k_max_ui_size, k_max_ui_size)
        , m_padding(0.0f, 0.0f, 0.0f, 0.0f)
        , m_margin(0.0f, 0.0f, 0.0f, 0.0f)
        , m_bounds(0.0f, 0.0f, 0.0f, 0.0f)
        , m_desired_size(0.0f, 0.0f)
        , m_measured_for(0.0f, 0.0f)
        , m_arranged_for(0.0f, 0.0f, 0.0f, 0.0f)
        , m_measure_valid(false)
        , m_arrange_valid(false)
        , m_snap_size(0.0f)
    {
    }

    void widget::set_name(core::string_view name)
    {
        m_name = name;
    }

    core::string_view widget::name() const noexcept
    {
        return m_name;
    }

    void widget::set_accent(accent_type a) noexcept
    {
        m_accent = a;
    }

    accent_type widget::accent() const noexcept
    {
        return m_accent;
    }

    void widget::set_semantic(semantic_type s) noexcept
    {
        m_semantic = s;
    }

    semantic_type widget::semantic() const noexcept
    {
        return m_semantic;
    }

    void widget::set_visible(bool v) noexcept
    {
        if (m_is_visible == v) {
            return;
        }
        m_is_visible = v;

        invalidate_layout();
    }

    bool widget::is_visible() const noexcept
    {
        return m_is_visible;
    }

    void widget::set_enabled(bool e) noexcept
    {
        m_is_enabled = e;
    }

    bool widget::is_enabled() const noexcept
    {
        return m_is_enabled;
    }

    bool widget::is_shown() const noexcept
    {
        const auto* n = this;
        while (n) {
            if (!n->is_visible()) {
                return false;
            }
            n = n->parent();
        }

        return true;
    }

    bool widget::is_active() const noexcept
    {
        const auto* n = this;
        while (n) {
            if (!n->is_visible() || !n->is_enabled()) {
                return false;
            }
            n = n->parent();
        }

        return true;
    }

    void widget::set_size(math::vec2 size) noexcept
    {
        if (m_size.almost_equal(size)) {
            return;
        }
        m_size = size;
        invalidate_layout();
    }

    math::vec2 widget::size() const noexcept
    {
        return m_size;
    }

    void widget::set_min_size(math::vec2 min_size) noexcept
    {
        if (m_min_size.almost_equal(min_size)) {
            return;
        }
        m_min_size = min_size;
        invalidate_layout();
    }

    math::vec2 widget::min_size() const noexcept
    {
        return m_min_size;
    }

    void widget::set_max_size(math::vec2 max_size) noexcept
    {
        if (m_max_size.almost_equal(max_size)) {
            return;
        }
        m_max_size = max_size;
        invalidate_layout();
    }

    math::vec2 widget::max_size() const noexcept
    {
        return m_max_size;
    }

    void widget::set_margin(const thickness4& margin) noexcept
    {
        m_margin = margin;
        invalidate_layout();
    }

    thickness4 widget::margin() const noexcept
    {
        return m_margin;
    }

    void widget::set_padding(const thickness4& padding) noexcept
    {
        m_padding = padding;
        invalidate_layout();
    }

    thickness4 widget::padding() const noexcept
    {
        return m_padding;
    }

    aabb2 widget::margin_box() const noexcept
    {
        return m_bounds.expanded(snap_round(m_margin, snap_size()));
    }

    aabb2 widget::bounds() const noexcept
    {
        return m_bounds;
    }

    aabb2 widget::content_box() const noexcept
    {
        return m_bounds.shrinked(snap_round(m_padding, snap_size()));
    }

    void widget::set_horizontal_alignment(alignment align) noexcept
    {
        if (m_h_align == align) {
            return;
        }
        m_h_align = align;
        invalidate_layout();
    }

    alignment widget::horizontal_alignment() const noexcept
    {
        return m_h_align;
    }

    void widget::set_vertical_alignment(alignment align) noexcept
    {
        if (m_v_align == align) {
            return;
        }
        m_v_align = align;
        invalidate_layout();
    }

    alignment widget::vertical_alignment() const noexcept
    {
        return m_v_align;
    }

    void widget::set_layouter(core::unique_ptr<basic_layouter> layouter) noexcept
    {
        m_layouter = std::move(layouter);
        invalidate_layout();
    }

    basic_layouter* widget::layouter() noexcept
    {
        return m_layouter.get();
    }

    const basic_layouter* widget::layouter() const noexcept
    {
        return m_layouter.get();
    }

    void widget::invalidate_layout() noexcept
    {
        for (widget* node = this; node; node = node->parent()) {
            node->m_measure_valid = false;
            node->m_arrange_valid = false;
        }
    }

    void widget::set_overlay(const overlay_placement& placement) noexcept
    {
        m_overlay = placement;

        // Moving an overlay does not change the layout of the others
        if (!m_is_overlay) {
            m_is_overlay = true;
            invalidate_layout();
        }
    }

    void widget::reset_overlay() noexcept
    {
        if (!m_is_overlay) {
            return;
        }
        m_is_overlay = false;
        invalidate_layout();
    }

    bool widget::is_overlay() const noexcept
    {
        return m_is_overlay;
    }

    const overlay_placement& widget::overlay() const noexcept
    {
        return m_overlay;
    }

    bool widget::in_layout() const noexcept
    {
        return m_is_visible && !m_is_overlay;
    }

    void widget::arrange_overlay(aabb2 window)
    {
        const auto* anchor_widget = parent();
        if (!m_is_overlay || !anchor_widget) {
            return;
        }

        const auto size = measure(window.size());
        const auto area = anchor_widget->bounds();

        auto pos = area.min + m_overlay.offset;
        pos.x += area.size().x * m_overlay.anchor.x - size.x * m_overlay.pivot.x;
        pos.y += area.size().y * m_overlay.anchor.y - size.y * m_overlay.pivot.y;

        // The position is snapped before arrange(), so the size does not jump while moving
        pos = snap_round(pos, snap_size());

        arrange_content(size);
        arrange({pos, pos + size});
    }

    math::vec2 widget::desired_size() const noexcept
    {
        return m_desired_size;
    }

    void widget::update(update_context& ctx)
    {
        const auto px = ctx.pixel_size();
        if (px != m_snap_size) {
            // The layout was snapped for another pixel size
            m_snap_size = px;
            m_measure_valid = false;
            m_arrange_valid = false;
        }

        on_update(ctx);
        for (auto& child : children()) {
            child.update(ctx);
        }
    }

    math::vec2 widget::measure(math::vec2 available)
    {
        // The same space as last time and nothing changed: the whole subtree is skipped
        if (m_measure_valid && available.almost_equal(m_measured_for)) {
            return m_desired_size;
        }

        const auto content_avail = resolve_content_avail(available);

        // Own content (text, image), a plain container has none
        auto content = measure_content(content_avail);

        // Content of the children
        math::vec2 children_size(0.0f, 0.0f);
        if (m_layouter) {
            children_size = m_layouter->measure(*this, content_avail);
        } else {
            for (auto& child : children()) {
                if (!child.in_layout()) {
                    continue;
                }

                const auto margin = snap_round(child.margin(), snap_size()).size();
                const auto avail = math::max(content_avail - margin, math::vec2(0.0f));
                const auto desired = child.measure(avail) + margin;

                children_size = math::max(children_size, desired);
            }
        }

        content = math::max(content, children_size);

        m_desired_size = snap_up(resolve_desired_size(content), snap_size());
        m_measured_for = available;
        m_measure_valid = true;
        return m_desired_size;
    }

    void widget::arrange(aabb2 final_bounds)
    {
        // The same rectangle as last time and nothing changed: the whole subtree is skipped
        if (m_arrange_valid && final_bounds.min.almost_equal(m_arranged_for.min) && final_bounds.max.almost_equal(m_arranged_for.max)) {
            return;
        }

        const auto sz = limit_size(final_bounds.size());
        m_bounds = snap_edges({final_bounds.min, final_bounds.min + sz}, snap_size());

        const auto cb = children_area();

        if (m_layouter) {
            m_layouter->arrange(*this, cb);
        } else {
            const auto content_size = cb.size();

            for (auto& child : children()) {
                if (!child.in_layout()) {
                    continue;
                }

                const auto margin = snap_round(child.margin(), snap_size());
                const auto desired = child.desired_size();

                const auto avail = math::max(content_size - margin.size(), math::vec2(0.0f));

                auto child_size = math::min(desired, avail);

                if (child.horizontal_alignment() == alignment::stretch) {
                    child_size.x = avail.x;
                }
                if (child.vertical_alignment() == alignment::stretch) {
                    child_size.y = avail.y;
                }

                const auto delta = avail - child_size;

                math::vec2 offset;

                switch (child.horizontal_alignment()) {
                case alignment::stretch:
                    [[fallthrough]];
                case alignment::start:
                    offset.x = 0.0f;
                    break;
                case alignment::center:
                    offset.x = delta.x * 0.5f;
                    break;
                case alignment::end:
                    offset.x = delta.x;
                    break;
                }

                switch (child.vertical_alignment()) {
                case alignment::stretch:
                    [[fallthrough]];
                case alignment::start:
                    offset.y = 0.0f;
                    break;
                case alignment::center:
                    offset.y = delta.y * 0.5f;
                    break;
                case alignment::end:
                    offset.y = delta.y;
                    break;
                }

                child.arrange_content(child_size);

                const auto min = cb.min + math::vec2(margin.left, margin.top) + offset;
                child.arrange({min, min + child_size});
            }
        }

        m_arranged_for = final_bounds;
        m_arrange_valid = true;
    }

    visual_state widget::resolve_visual_state(visual_state inherited) const noexcept
    {
        if (is_overlay()) {
            return inherited & ~visual_state_flags::hovered & ~visual_state_flags::pressed;
        }
        return inherited;
    }

    void widget::on_draw(draw_context& ctx, visual_state state) const
    {
        if (state.has_flag(visual_state_flags::debug_draw)) {
            auto&      r = ctx.renderer();
            const auto cb = content_box().snapped(snap_size());
            const auto bb = bounds().snapped(snap_size());
            const auto mb = margin_box().snapped(snap_size());

            // The boxes are shown for the widget that ui_root found under the cursor
            if (state.has_flag(visual_state_flags::debug_hovered)) {
                if (!cb.is_empty()) {
                    r.quad(cb).fill_color(k_debug_content_box_color).draw();
                }

                if (!m_padding.is_zero()) {
                    r.quad(bb).cut_quad(cb).fill_color(k_debug_padding_box_color).draw();
                }

                if (!m_margin.is_zero()) {
                    r.quad(mb).cut_rect(bb).fill_color(k_debug_margin_box_color).draw();
                }
            }

            // The outline of the hit box is drawn for every widget
            ctx.painter().draw_debug_rect(ctx, bb, 2.0f, k_debug_hit_box_color);
        }

        if (state.has_flag(visual_state_flags::debug_show_info)) {
            draw_debug_info(*this, ctx.overlay(), state);
        }
    }

    bool widget::hit_test(math::vec2 pos) const noexcept
    {
        return m_bounds.contains_point(pos);
    }

    bool widget::supports(widget_capability) const noexcept
    {
        return false;
    }

    bool widget::on_mouse_down(const mouse_down_event_args&)
    {
        return false;
    }

    bool widget::on_mouse_move(const mouse_move_event_args&)
    {
        return false;
    }

    bool widget::on_mouse_delta_move(const mouse_delta_move_event_args&)
    {
        return false;
    }

    bool widget::on_mouse_up(const mouse_up_event_args&)
    {
        return false;
    }

    bool widget::on_mouse_click(const mouse_click_event_args&)
    {
        return false;
    }

    bool widget::on_mouse_wheel(const mouse_wheel_event_args&)
    {
        return false;
    }

    void widget::on_mouse_capture_lost(const mouse_capture_lost_event_args&)
    {
    }

    void widget::on_mouse_enter(const mouse_enter_event_args&)
    {
    }

    void widget::on_mouse_leave(const mouse_leave_event_args&)
    {
    }

    void widget::on_focus_gained()
    {
    }

    void widget::on_focus_lost()
    {
    }

    bool widget::on_key_down(const keyboard_key_down_event_args&)
    {
        return false;
    }

    bool widget::on_key_up(const keyboard_key_up_event_args&)
    {
        return false;
    }

    bool widget::on_key_press(const key_press_event_args&)
    {
        return false;
    }

    bool widget::on_command(const command_event_args&)
    {
        return false;
    }

    void widget::set_content_offset(math::vec2 offset) noexcept
    {
        if (offset.almost_equal(m_content_offset)) {
            return;
        }
        m_content_offset = offset;
        invalidate_arrange();
    }

    math::vec2 widget::content_offset() const noexcept
    {
        return m_content_offset;
    }

    math::vec2 widget::measure_content(math::vec2)
    {
        return math::vec2(0.0f, 0.0f);
    }

    void widget::on_update(update_context& ctx)
    {
    }

    void widget::arrange_content(math::vec2)
    {
    }

    void widget::invalidate_arrange() noexcept
    {
        for (widget* n = this; n; n = n->parent()) {
            n->m_arrange_valid = false;
        }
    }

    math::vec2 widget::limit_size(math::vec2 size) const noexcept
    {
        const auto min_sz = math::max(snap_round(m_padding, snap_size()).size(), m_min_size);
        const auto max_sz = math::max(min_sz, m_max_size);
        return math::clamp(size, min_sz, max_sz);
    }

    math::vec2 widget::resolve_content_avail(math::vec2 available) const noexcept
    {
        const bool fixed_width = m_size.width > 0.0f;
        const bool fixed_height = m_size.height > 0.0f;

        const auto pad_size = snap_round(m_padding, snap_size()).size();
        const auto min_sz = math::max(math::vec2(0.0f, 0.0f), m_min_size - pad_size);
        const auto max_sz = math::max(min_sz, m_max_size - pad_size);
        const auto offered = math::vec2{
            fixed_width ? math::min(m_size.width, available.width) : available.width,
            fixed_height ? math::min(m_size.height, available.height) : available.height
        };

        return math::clamp(offered - pad_size, min_sz, max_sz);
    }

    math::vec2 widget::resolve_desired_size(math::vec2 content_size) const noexcept
    {
        const bool fixed_width = m_size.width > 0.0f;
        const bool fixed_height = m_size.height > 0.0f;

        const auto from_content = content_size + snap_round(m_padding, snap_size()).size();

        math::vec2 desired;
        desired.width = fixed_width ? m_size.width : from_content.width;
        desired.height = fixed_height ? m_size.height : from_content.height;

        return limit_size(desired);
    }

    aabb2 widget::children_area() const noexcept
    {
        const auto cb = content_box();
        // Scrolling moves the content by whole pixels, so the sizes do not change.
        // m_content_offset stays unrounded, small scroll steps are not lost
        const auto offset = snap_round(m_content_offset, snap_size());
        return {cb.min - offset, cb.max - offset};
    }

    float widget::snap_size() const noexcept
    {
        return m_snap_size;
    }

} // namespace tavros::ui
