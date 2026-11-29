#pragma once

#include <tavros/ui/view.hpp>

namespace tavros::ui
{

    enum class button_kind : uint8
    {
        secondary,
        primary,
    };

    class button_view : public view
    {
    public:
        using click_handler = std::function<void(view*)>;

        button_view(core::string_view name);
        ~button_view() noexcept override = default;

        void              set_text(std::string_view str);
        core::string_view text() const noexcept;

        void set_kind(button_kind kind) noexcept;

        void set_font_size(float size) noexcept;

        void set_on_click(click_handler handler);

        /// When disabled, padding, border, radius and min size are not taken from the style.
        void set_style_metrics_enabled(bool enabled) noexcept;

        void       resolve(ui_context& ctx) override;
        math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
        void       draw(ui_context& ctx) override;

        void on_mouse_down(const mouse_down_event_args& e) override;
        void on_mouse_up(const mouse_up_event_args& e) override;
        void on_key_down(const keyboard_key_down_event_args& e) override;
        void on_key_up(const keyboard_key_up_event_args& e) override;
        void on_focus_gained() override;
        void on_focus_lost() override;

        button_view* as_button() noexcept override;

    private:
        void click();

    private:
        click_handler       m_on_click;
        core::string        m_str;
        renderer::rich_text m_text;
        geometry::aabb2     m_text_layout;
        uint32              m_style_revision = 0;
        button_kind         m_kind = button_kind::secondary;
        float               m_font_size = 11.0f;
        bool                m_use_style_metrics = true;
        bool                m_dirty_text = true;
        bool                m_key_pressed = false;
    };

} // namespace tavros::ui
