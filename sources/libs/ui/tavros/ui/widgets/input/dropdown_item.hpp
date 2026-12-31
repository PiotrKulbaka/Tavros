#pragma once

#include <tavros/ui/widgets/display/labeled_icon.hpp>

namespace tavros::ui
{

    /// @brief Element of a dropdown: a clickable labeled_icon with a check mark when it is selected.
    class dropdown_item : public labeled_icon
    {
    public:
        using click_handler = std::function<void()>;

        explicit dropdown_item(core::string_view text);
        ~dropdown_item() noexcept override = default;

        void set_selected(bool selected) noexcept;
        bool is_selected() const noexcept;

        void set_on_clicked(click_handler handler);

        void on_draw(draw_context& ctx, visual_state state) const override;

        bool supports(widget_capability capability) const noexcept override;
        bool on_mouse_down(const mouse_down_event_args& e) override;
        bool on_mouse_click(const mouse_click_event_args& e) override;

    private:
        click_handler m_on_clicked;
        bool          m_selected = false;
    };

} // namespace tavros::ui
