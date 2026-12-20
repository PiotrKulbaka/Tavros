#include <tavros/ui/widget.hpp>

#include <tavros/core/debug/unreachable.hpp>

#include <utility>

namespace tavros::ui
{

    namespace
    {
        void draw_debug_info(const widget& w, debug_overlay& overlay, core::flags<visual_state> state)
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
                    .text("; Active:").val(w.is_active()).ln();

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

            write_flag(visual_state::hovered, "hovered");
            write_flag(visual_state::pressed, "pressed");
            write_flag(visual_state::focused, "focused");
            write_flag(visual_state::disabled, "disabled");
            write_flag(visual_state::active, "active");
            write_flag(visual_state::selected, "selected");

            if (!has_flags) {
                overlay.text("none");
            }

            overlay.ln(2);

            overlay.header("Layout").ln()
                .label("Horizontal align:").val(static_cast<int32>(w.horizontal_alignment())).ln()
                .label("Vertical align:").val(static_cast<int32>(w.vertical_alignment())).ln()
                .label("Layouter:").val(w.layouter() ? typeid(*w.layouter()).name() : "nullptr").ln(2);

            overlay.header("Geometry").ln()
                .label("Size:").text("Explicit: ").val_size(w.size()).text("; Measured: ").val_size(w.desired_size()).ln()
                .label("Restrictions:").text("Min: ").val_size(w.min_size()).text("; Max: ").val_size(w.max_size()).ln()
                .label("Margin:").val(w.margin()).text("; Size: ").val_size(w.margin().size()).ln()
                .label("Border:").val(w.border()).text("; Size: ").val_size(w.border().size()).ln()
                .label("Padding:").val(w.padding()).text("; Size: ").val_size(w.padding().size()).ln()
                .label("Border box:").val(w.border_box()).text("; Size: ").val_size(w.border_box().size()).ln()
                .label("Margin box:").val(w.margin_box()).text("; Size: ").val_size(w.margin_box().size()).ln()
                .label("Padding box:").val(w.padding_box()).text("; Size: ").val_size(w.padding_box().size()).ln()
                .label("Content box:").val(w.content_box()).text("; Size: ").val_size(w.content_box().size()).ln(2);
            // clang-format on
        }
    } // namespace

    widget::widget(core::string_view name) noexcept
        : m_name(name)
        , m_is_visible(true)
        , m_is_enabled(true)
        , m_h_align(h_alignment::left)
        , m_v_align(v_alignment::top)
        , m_border_box_desired_size(0.0f, 0.0f)
        , m_border_box_min_size(0.0f, 0.0f)
        , m_border_box_max_size(k_max_ui_size, k_max_ui_size)
        , m_padding(0.0f, 0.0f, 0.0f, 0.0f)
        , m_border(0.0f, 0.0f, 0.0f, 0.0f)
        , m_margin(0.0f, 0.0f, 0.0f, 0.0f)
        , m_border_box(0.0f, 0.0f, 0.0f, 0.0f)
        , m_desired_size(0.0f, 0.0f)
        , m_measured_for(0.0f, 0.0f)
        , m_arranged_for(0.0f, 0.0f, 0.0f, 0.0f)
        , m_measure_valid(false)
        , m_arrange_valid(false)
    {
    }

    widget::~widget() noexcept
    {
    }

    core::string_view widget::name() const noexcept
    {
        return m_name;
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
        if (m_border_box_desired_size.almost_equal(size)) {
            return;
        }
        m_border_box_desired_size = size;
        invalidate_layout();
    }

    math::vec2 widget::size() const noexcept
    {
        return m_border_box_desired_size;
    }

    void widget::set_min_size(math::vec2 min_size) noexcept
    {
        if (m_border_box_min_size.almost_equal(min_size)) {
            return;
        }
        m_border_box_min_size = min_size;
        invalidate_layout();
    }

    math::vec2 widget::min_size() const noexcept
    {
        return m_border_box_min_size;
    }

    void widget::set_max_size(math::vec2 max_size) noexcept
    {
        if (m_border_box_max_size.almost_equal(max_size)) {
            return;
        }
        m_border_box_max_size = max_size;
        invalidate_layout();
    }

    math::vec2 widget::max_size() const noexcept
    {
        return m_border_box_max_size;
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

    void widget::set_border(const thickness4& border) noexcept
    {
        m_border = border;
        invalidate_layout();
    }

    thickness4 widget::border() const noexcept
    {
        return m_border;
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
        return m_border_box.expanded(m_margin);
    }

    aabb2 widget::border_box() const noexcept
    {
        return m_border_box;
    }

    aabb2 widget::padding_box() const noexcept
    {
        return m_border_box.shrinked(m_border);
    }

    aabb2 widget::content_box() const noexcept
    {
        return padding_box().shrinked(m_padding);
    }

    void widget::set_horizontal_alignment(h_alignment align) noexcept
    {
        if (m_h_align == align) {
            return;
        }
        m_h_align = align;
        invalidate_layout();
    }

    h_alignment widget::horizontal_alignment() const noexcept
    {
        return m_h_align;
    }

    void widget::set_vertical_alignment(v_alignment align) noexcept
    {
        if (m_v_align == align) {
            return;
        }
        m_v_align = align;
        invalidate_layout();
    }

    v_alignment widget::vertical_alignment() const noexcept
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

    bool widget::needs_layout() const noexcept
    {
        return !m_measure_valid || !m_arrange_valid;
    }

    math::vec2 widget::desired_size() const noexcept
    {
        return m_desired_size;
    }

    math::vec2 widget::measure(ui_context& ctx, math::vec2 available_border_box_size) noexcept
    {
        // The same space as last time and nothing changed: the whole subtree is skipped
        if (m_measure_valid && available_border_box_size.almost_equal(m_measured_for)) {
            return m_desired_size;
        }

        const auto content_avail = resolve_content_avail(available_border_box_size);

        // Own content (text, image), a plain container has none
        auto content = measure_content(ctx, content_avail);

        // Content of the children
        math::vec2 children_size(0.0f, 0.0f);
        if (m_layouter) {
            children_size = m_layouter->measure(*this, ctx, content_avail);
        } else {
            for (auto& child : children()) {
                if (!child.is_visible()) {
                    continue;
                }

                const auto margin = child.margin().size();
                const auto avail = math::max(content_avail - margin, math::vec2(0.0f));
                const auto desired = child.measure(ctx, avail) + margin;

                children_size = math::max(children_size, desired);
            }
        }

        content = math::max(content, children_size);

        m_desired_size = resolve_desired_size(content);
        m_measured_for = available_border_box_size;
        m_measure_valid = true;
        return m_desired_size;
    }

    void widget::arrange(aabb2 border_box_bounds) noexcept
    {
        // The same rectangle as last time and nothing changed: the whole subtree is skipped
        if (m_arrange_valid && border_box_bounds.min.almost_equal(m_arranged_for.min) && border_box_bounds.max.almost_equal(m_arranged_for.max)) {
            return;
        }

        const auto sz = limit_border_box_size(border_box_bounds.size());
        m_border_box = {border_box_bounds.min, border_box_bounds.min + sz};

        const auto cb = content_box();

        if (m_layouter) {
            m_layouter->arrange(*this, cb);
        } else {
            const auto content_size = cb.size();

            for (auto& child : children()) {
                if (!child.is_visible()) {
                    continue;
                }

                const auto margin = child.margin();
                const auto desired = child.desired_size();

                const auto avail = math::max(content_size - margin.size(), math::vec2(0.0f));

                const auto child_size = math::min(desired, avail);
                const auto delta = avail - child_size;

                math::vec2 offset;

                switch (child.horizontal_alignment()) {
                case h_alignment::left:
                    offset.x = 0.0f;
                    break;
                case h_alignment::center:
                    offset.x = delta.x * 0.5f;
                    break;
                case h_alignment::right:
                    offset.x = delta.x;
                    break;
                }

                switch (child.vertical_alignment()) {
                case v_alignment::top:
                    offset.y = 0.0f;
                    break;
                case v_alignment::center:
                    offset.y = delta.y * 0.5f;
                    break;
                case v_alignment::bottom:
                    offset.y = delta.y;
                    break;
                }

                const auto min = cb.min + math::vec2(margin.left, margin.top) + offset;
                child.arrange({min, min + child_size});
            }
        }

        m_arranged_for = border_box_bounds;
        m_arrange_valid = true;
    }

    math::vec2 widget::measure_content(ui_context& ctx, math::vec2 content_avail) noexcept
    {
        TAV_UNUSED(ctx);
        TAV_UNUSED(content_avail);
        return math::vec2(0.0f, 0.0f);
    }

    void widget::draw(ui_context& ctx, core::flags<visual_state> state)
    {
        auto& r = ctx.ui_renderer();

        if (state.has_flag(visual_state::debug_draw)) {
            auto cb = content_box().rounded();
            auto pb = padding_box().rounded();
            auto bb = border_box().rounded();
            auto mb = margin_box().rounded();

            // The boxes are shown for the widget that ui_root found under the cursor
            if (state.has_flag(visual_state::debug_hovered)) {
                if (!cb.is_empty()) {
                    r.quad(cb).fill_color(k_debug_content_box_color).draw();
                }

                if (!m_padding.is_zero()) {
                    r.quad(pb).cut_quad(cb).fill_color(k_debug_padding_box_color).draw();
                }

                if (!m_border.is_zero()) {
                    r.quad(bb).cut_quad(pb).fill_color(k_debug_border_box_color).draw();
                }

                if (!m_margin.is_zero()) {
                    r.quad(mb).cut_rect(bb).fill_color(k_debug_margin_box_color).draw();
                }
            }

            // The outline of the hit box is drawn for every widget
            auto ob = bb.expanded(static_cast<float>(k_debug_hit_box_line_thickness * 0.5));
            auto ib = bb.shrinked(static_cast<float>(k_debug_hit_box_line_thickness * 0.5));
            r.quad(ob.rounded()).cut_quad(ib.rounded()).fill_color(k_debug_hit_box_color).draw();
        }

        if (state.has_flag(visual_state::debug_show_info)) {
            draw_debug_info(*this, ctx.overlay(), state);
        }
    }

    bool widget::hit_test(math::vec2 pos) const noexcept
    {
        return m_border_box.contains_point(pos);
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

    math::vec2 widget::limit_border_box_size(math::vec2 border_box_size) const noexcept
    {
        const auto min_sz = math::max(m_padding.size() + m_border.size(), m_border_box_min_size);
        const auto max_sz = math::max(min_sz, m_border_box_max_size);
        return math::clamp(border_box_size, min_sz, max_sz);
    }

    math::vec2 widget::resolve_content_avail(math::vec2 available_border_box_size) const noexcept
    {
        const bool fixed_width = m_border_box_desired_size.width > 0.0f;
        const bool fixed_height = m_border_box_desired_size.height > 0.0f;

        const auto pad_size = m_padding.size() + m_border.size();
        const auto min_sz = math::max(math::vec2(0.0f, 0.0f), m_border_box_min_size - pad_size);
        const auto max_sz = math::max(min_sz, m_border_box_max_size - pad_size);
        const auto measure_border_box_size = math::vec2{
            fixed_width ? math::min(m_border_box_desired_size.width, available_border_box_size.width) : available_border_box_size.width,
            fixed_height ? math::min(m_border_box_desired_size.height, available_border_box_size.height) : available_border_box_size.height
        };

        return math::clamp(measure_border_box_size - pad_size, min_sz, max_sz);
    }

    math::vec2 widget::resolve_desired_size(math::vec2 content_size) const noexcept
    {
        const bool fixed_width = m_border_box_desired_size.width > 0.0f;
        const bool fixed_height = m_border_box_desired_size.height > 0.0f;

        auto min_desired_size = content_size + padding().size() + border().size();

        math::vec2 desired;
        desired.width = fixed_width ? m_border_box_desired_size.width : min_desired_size.width;
        desired.height = fixed_height ? m_border_box_desired_size.height : min_desired_size.height;

        return limit_border_box_size(desired);
    }

} // namespace tavros::ui
