#pragma once

#include <tavros/ui/widgets/display/labeled_icon.hpp>
#include <tavros/ui/widgets/input/dropdown_item.hpp>
#include <tavros/ui/widgets/structural/scroll_view.hpp>

#include <initializer_list>

namespace tavros::ui
{

    /**
     * @brief A header with the selected value and a scrollable list of items under it.
     *
     * @details The dropdown itself is the header: a labeled_icon with an arrow on the right.
     *          The list is an overlay anchored to the bottom left corner of the dropdown: it does
     *          not take place in the layout and is not clipped by the parents. The dropdown takes the
     *          keyboard focus, so the list is closed by Esc and when the focus leaves the dropdown
     *          (a click outside, deactivation of the window). The items must not be focusable,
     *          and neither must the list.
     */
    class dropdown : public labeled_icon
    {
    public:
        using select_handler = std::function<void(dropdown&, int32)>;

        dropdown();
        ~dropdown() noexcept override = default;

        /// @brief Adds an item, returns its index.
        int32 add_item(core::string_view text);

        void add_items(core::buffer_view<const core::string_view> texts);

        /// @brief Removes all items. The handler is not called.
        void clear_items();

        /// @brief Replaces the items with the strings of the range.
        template<class Range>
        void set_items(const Range& texts)
        {
            clear_items();
            for (const auto& text : texts) {
                add_item(text);
            }
        }

        int32 item_count() const noexcept;

        /// @brief Text of the header while nothing is selected.
        void set_placeholder(core::string_view text);

        /// @brief Selects an item, -1 - nothing. The handler is called if the selection changed.
        void set_selected_index(int32 index);

        int32 selected_index() const noexcept;

        void set_on_selected(select_handler handler);

        void set_open(bool open) noexcept;
        bool is_open() const noexcept;

        void set_max_list_height(float height) noexcept;

        bool supports(widget_capability capability) const noexcept override;

        bool on_mouse_down(const mouse_down_event_args& e) override;
        bool on_mouse_click(const mouse_click_event_args& e) override;

    protected:
        void on_update(update_context& ctx) override;
        void on_focus_lost() override;
        bool on_key_down(const keyboard_key_down_event_args& e) override;
        bool on_mouse_wheel(const mouse_wheel_event_args& e) override;
        bool on_command(const command_event_args& e) override;

    private:
        void update_header();

    private:
        // A pool: cleared items are hidden and reused. Only the first m_count are in use.
        // The items are declared first, so they are destroyed after the list that shows them
        core::vector<core::unique_ptr<dropdown_item>> m_items;

        scroll_view m_list;

        core::string   m_placeholder;
        select_handler m_on_selected;
        int32          m_count = 0;
        int32          m_selected = -1;
        bool           m_open = false;
    };

} // namespace tavros::ui
