#pragma once

#include <tavros/ui/view.hpp>

namespace tavros::ui
{

    class radio_button_view : public view
    {
    public:
        using select_handler = std::function<void(radio_button_view*)>;

        radio_button_view(core::string_view name);
        ~radio_button_view() noexcept override = default;

        void              set_text(std::string_view str);
        core::string_view text() const noexcept;

        /**
         * @brief Sets the state without invoking the select handler.
         * @note `true` unchecks all radio button siblings, so call it after the view has been added to its parent.
         */
        void set_checked(bool checked) noexcept;
        bool is_checked() const noexcept;

        /// Checked radio button of the group (this one or a sibling), nullptr if none
        radio_button_view* checked_in_group() noexcept;

        /// Invoked when the user selects this button
        void set_on_select(select_handler handler);

        void set_font_size(float size) noexcept;

        /// Styles of the circle itself (not of the whole row)
        void set_box_style(const base_style& unchecked, const base_style& checked) noexcept;

        void       resolve(ui_context& ctx) override;
        math::vec2 measure(math::vec2 available_border_box_size) noexcept override;
        void       draw(ui_context& ctx) override;

        void on_mouse_down(const mouse_down_event_args& e) override;
        void on_mouse_up(const mouse_up_event_args& e) override;
        void on_key_down(const keyboard_key_down_event_args& e) override;
        void on_key_up(const keyboard_key_up_event_args& e) override;
        void on_focus_lost() override;

        radio_button_view* as_radio_button() noexcept override;

    private:
        void select();
        void uncheck_siblings() noexcept;

    private:
        select_handler      m_on_select;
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
