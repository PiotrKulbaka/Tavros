#pragma once

#include <tavros/ui/view.hpp>

namespace tavros::ui
{

    class checkbox_view : public view
    {
    public:
        using change_handler = std::function<void(checkbox_view*, bool)>;

        checkbox_view(core::string_view name);
        ~checkbox_view() noexcept override = default;

        void              set_text(std::string_view str);
        core::string_view text() const noexcept;

        /// Does not invoke the change handler
        void set_checked(bool checked) noexcept;
        bool is_checked() const noexcept;

        void set_on_change(change_handler handler);

        void set_font_size(float size) noexcept;

        /// Styles of the box itself (not of the whole row)
        void set_box_style(const base_style& unchecked, const base_style& checked) noexcept;

        void       resolve(ui_context& ctx) override;
        math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
        void       draw(ui_context& ctx) override;

        void on_mouse_down(const mouse_down_event_args& e) override;
        void on_mouse_up(const mouse_up_event_args& e) override;
        void on_key_down(const keyboard_key_down_event_args& e) override;
        void on_key_up(const keyboard_key_up_event_args& e) override;
        void on_focus_lost() override;

    private:
        void toggle();

    private:
        change_handler      m_on_change;
        core::string        m_str;
        renderer::rich_text m_text;
        geometry::aabb2     m_text_layout;
        base_style          m_box_unchecked;
        base_style          m_box_checked;
        float               m_font_size = 12.0f; // pt
        float               m_box_size = 0.0f;   // px
        float               m_spacing = 0.0f;    // px
        uint32              m_style_revision = 0;
        bool                m_checked = false;
        bool                m_dirty_text = true;
        bool                m_key_pressed = false;
    };

} // namespace tavros::ui
