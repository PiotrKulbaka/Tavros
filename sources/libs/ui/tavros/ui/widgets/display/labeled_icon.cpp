#include <tavros/ui/widgets/display/labeled_icon.hpp>

#include <tavros/ui/layout/linear_layouter.hpp>

namespace tavros::ui
{

    labeled_icon::labeled_icon()
    {
        set_layouter(core::make_unique<linear_layouter>(content_flow::left_to_right, k_labled_icon_default_spacing, arrangement_strategy::space_between));

        m_icon.set_horizontal_alignment(alignment::center);
        m_icon.set_vertical_alignment(alignment::center);

        m_label.set_text_alignment(text_align::center);
        m_label.set_horizontal_alignment(alignment::center);
        m_label.set_vertical_alignment(alignment::center);

        add_child(&m_icon, &m_label);
    }

    void labeled_icon::set_text(core::string_view text)
    {
        m_label.set_text(text);
    }

    core::string_view labeled_icon::text() const noexcept
    {
        return m_label.text();
    }

    icon_view& labeled_icon::icon() noexcept
    {
        return m_icon;
    }

    const icon_view& labeled_icon::icon() const noexcept
    {
        return m_icon;
    }

    ui::label& labeled_icon::label() noexcept
    {
        return m_label;
    }

    const ui::label& labeled_icon::label() const noexcept
    {
        return m_label;
    }

    void labeled_icon::set_content_flow(content_flow flow) noexcept
    {
        if (layouter()) {
            auto* lay = static_cast<linear_layouter*>(layouter());
            if (flow != lay->flow()) {
                lay->set_content_flow(flow);
                invalidate_layout();
            }
        }
    }

    content_flow labeled_icon::flow() const noexcept
    {
        if (layouter()) {
            return static_cast<const linear_layouter*>(layouter())->flow();
        }
        return content_flow::top_to_bottom;
    }

} // namespace tavros::ui
