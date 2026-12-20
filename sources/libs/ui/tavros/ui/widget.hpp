#pragma once

#include <tavros/ui/base.hpp>
#include <tavros/ui/ui_context.hpp>
#include <tavros/ui/input/events.hpp>
#include <tavros/ui/layout/layouter.hpp>
#include <tavros/core/math.hpp>
#include <tavros/core/flags.hpp>

#include <tavros/core/containers/hierarchy.hpp>

namespace tavros::ui
{

    class ui_root;
    class button;
    // class radio_button_view;

    /**
     * @brief Base node of the UI hierarchy.
     *
     * Uses the **border-box** sizing model: primary dimensions (`size`, `min_size`, `max_size`,
     * and `m_border_box`) include both `border` and `padding`, while excluding `margin`.
     */
    class widget : public core::hierarchy<widget>
    {
    public:
        widget(core::string_view name) noexcept;
        virtual ~widget() noexcept;

        core::string_view name() const noexcept;

        /// @brief Sets the own visibility flag. A hidden widget and its subtree are not drawn and receive no input.
        void set_visible(bool v) noexcept;

        /// @brief Own visibility flag, parents are not considered. See is_shown().
        bool is_visible() const noexcept;

        /// @brief Sets the own enabled flag. A disabled widget and its subtree are drawn but receive no input.
        void set_enabled(bool e) noexcept;

        /// @brief Own enabled flag, parents are not considered. See is_active().
        bool is_enabled() const noexcept;

        /// @brief Effective visibility: the widget and all its parents are visible.
        bool is_shown() const noexcept;

        /// @brief Effective interactivity: the widget and all its parents are visible and enabled.
        bool is_active() const noexcept;

        void       set_size(math::vec2 size) noexcept;         // bounds size
        math::vec2 size() const noexcept;                      // bounds size

        void       set_min_size(math::vec2 min_size) noexcept; // min bounds size
        math::vec2 min_size() const noexcept;                  // min bounds size

        void       set_max_size(math::vec2 max_size) noexcept; // max bounds size
        math::vec2 max_size() const noexcept;                  // max bounds size

        void       set_margin(const thickness4& margin) noexcept;
        thickness4 margin() const noexcept;

        void       set_border(const thickness4& border) noexcept;
        thickness4 border() const noexcept;

        void       set_padding(const thickness4& padding) noexcept;
        thickness4 padding() const noexcept;

        /**
         * @brief Outer bounding box including `margin`.
         * @return `border_box().expanded(m_margin)`. Used by parent containers for layout spacing.
         */
        aabb2 margin_box() const noexcept;

        /**
         * @brief Visual bounding box of the widget, including `border` and `padding` (excluding `margin`).
         * @return Base `m_border_box` used for background/border rendering and `hit_test()`.
         */
        aabb2 border_box() const noexcept;

        /**
         * @brief Inner area inside the `border`, still including `padding`.
         * @return `border_box().shrinked(m_border)`. Ideal for scissor/clip rectangle bounds.
         */
        aabb2 padding_box() const noexcept;

        /**
         * @brief Innermost working area for widget content and child elements.
         * @return `padding_box().shrinked(m_padding)`.
         */
        aabb2 content_box() const noexcept;

        void        set_horizontal_alignment(h_alignment align) noexcept; // Self alignment
        h_alignment horizontal_alignment() const noexcept;                // Self alignment

        void        set_vertical_alignment(v_alignment align) noexcept;   // Self alignment
        v_alignment vertical_alignment() const noexcept;                  // Self alignment

        /**
         * @brief Sets the layouter that places the children, nullptr restores the simple layout.
         *
         * @details Without a layouter the children lie on top of each other: every child fills the
         *          content box, and the content size is the biggest child.
         *
         *          Contract of a layouter: in measure() it asks the children with `child.measure()`,
         *          in arrange() it does not measure again, it reads `child.desired_size()` (the last
         *          answer of the child) and places the child with `child.arrange()`.
         *
         * @note If a setting of the layouter changes, call invalidate_layout() of the widget.
         */
        void set_layouter(core::unique_ptr<basic_layouter> layouter) noexcept;

        /// @brief Returns the layouter of the children, nullptr if the simple layout is used.
        basic_layouter* layouter() noexcept;

        /// @brief Returns the layouter of the children, nullptr if the simple layout is used.
        const basic_layouter* layouter() const noexcept;

        /**
         * @brief Marks the layout of the widget and of all its parents as outdated.
         *
         * @details Goes from the widget down to the root: each of them has to measure and arrange again.
         *          The setters of the size, margin, border, padding, alignment, visibility and layouter call
         *          it themselves. A derived widget calls it when something that changes its content size
         *          is changed (the text of a label, the image of a picture).
         */
        void invalidate_layout() noexcept;

        /// @brief Returns true if measure() or arrange() have to do the work again.
        bool needs_layout() const noexcept;

        /**
         * @brief Returns the answer of the last measure().
         * @return Desired size in `border_box` coordinates, margin is not included. Valid after measure().
         * @note This is not size(): size() is the explicit size set by the user, it is only one of the inputs of measure().
         */
        math::vec2 desired_size() const noexcept;

        /**
         * @brief First layout pass (Measure): computes the widget's desired size.
         * @param available_border_box_size Maximum space offered by the parent (including `border` and `padding`, excluding `margin`).
         * @return Desired size in `border_box` coordinates.
         * @details The answer is cached: if the same space is offered again and the layout is not
         *          invalidated, the whole subtree is skipped.
         */
        math::vec2 measure(ui_context& ctx, math::vec2 available_border_box_size) noexcept;

        /**
         * @brief Second layout pass (Arrange): assigns the final position and size to the widget
         *        and places its children.
         * @param border_box_bounds Final rectangle in UI/screen space (excluding `margin`).
         * @details Skipped together with the whole subtree if the same rectangle is given again
         *          and the layout is not invalidated.
         */
        void arrange(aabb2 border_box_bounds) noexcept;

        /**
         * @brief Renders the widget and its children.
         * @note Standard traversal order: self (background/border/content) first, followed by children in z-order.
         */
        virtual void draw(ui_context& ctx, core::flags<visual_state> state);

        /**
         * @brief Tests whether a point lies within the interactive bounds of the widget.
         * @param pos Point in UI/screen space.
         * @return `true` if `pos` is inside `border_box` (respecting `border_radius` if overridden).
         */
        virtual bool hit_test(math::vec2 pos) const noexcept;

        /// @brief
        virtual bool supports(widget_capability capability) const noexcept;


        /// @brief Invoked when a mouse button is pressed while the pointer is over this widget or captured by it.
        virtual bool on_mouse_down(const mouse_down_event_args&);

        /// @brief Invoked when the mouse pointer moves within this widget or while captured by it.
        virtual bool on_mouse_move(const mouse_move_event_args&);

        /// @brief
        virtual bool on_mouse_delta_move(const mouse_delta_move_event_args&);

        /// @brief Invoked when a mouse button is released over this widget or while captured by it.
        virtual bool on_mouse_up(const mouse_up_event_args&);

        /// @brief
        virtual bool on_mouse_click(const mouse_click_event_args&);

        /// @brief Invoked when the mouse wheel is scrolled while the pointer is over this widget.
        virtual bool on_mouse_wheel(const mouse_wheel_event_args&);

        /// @brief
        virtual void on_mouse_capture_lost(const mouse_capture_lost_event_args&);

        /// @brief Invoked once when the mouse pointer enters `border_box` bounds (`m_is_entered` becomes `true`).
        virtual void on_mouse_enter(const mouse_enter_event_args&);

        /// @brief Invoked once when the mouse pointer leaves `border_box` bounds (`m_is_entered` becomes `false`).
        virtual void on_mouse_leave(const mouse_leave_event_args&);


        /// @brief The widget received the keyboard focus.
        virtual void on_focus_gained();

        /// @brief The widget lost the keyboard focus.
        virtual void on_focus_lost();

        /// @brief Invoked when a keyboard key is pressed while this widget holds input focus.
        virtual bool on_key_down(const keyboard_key_down_event_args&);

        /// @brief Invoked when a keyboard key is released while this widget holds input focus.
        virtual bool on_key_up(const keyboard_key_up_event_args&);

        /// @brief Invoked when a character input event is generated while this widget holds input focus.
        virtual bool on_key_press(const key_press_event_args&);


        /// @brief A system command (copy, paste, ...). Needs widget_capability::command.
        virtual bool on_command(const command_event_args&);


    protected:
        /**
         * @brief Measures the own content of the widget, without `border`, `padding` and children.
         * @param content_avail Space offered to the content (border and padding already subtracted).
         * @return Size that the own content needs, {0, 0} by default.
         * @details A widget with its own content (label, image) overrides it. The children are measured
         *          by measure() itself, the result is the biggest of the two sizes.
         */
        virtual math::vec2 measure_content(ui_context& ctx, math::vec2 content_avail) noexcept;

        /**
         * @brief Clamps a `border_box` size to valid min/max constraints.
         * @details Ensures the size never shrinks below `m_padding.size() + m_border.size()`
         *          or `m_border_box_min_size`, and does not exceed `m_border_box_max_size`.
         */
        math::vec2 limit_border_box_size(math::vec2 border_box_size) const noexcept;

        /**
         * @brief Computes the available space for `content_box` during the measure pass.
         * @param available_border_box_size Available `border_box` size offered by the parent.
         * @return Clamped content space after capping by `m_border_box_desired_size` (for axes where > 0)
         *         and subtracting `m_border` + `m_padding`.
         */
        math::vec2 resolve_content_avail(math::vec2 available_border_box_size) const noexcept;

        /**
         * @brief Resolves the final desired `border_box` size from measured content dimensions.
         * @param content_size Size required by the inner content or children.
         * @return Explicit `m_border_box_desired_size` on axes where > 0, or `content_size + padding + border`
         *         otherwise, clamped via `limit_border_box_size()`.
         */
        math::vec2 resolve_desired_size(math::vec2 content_size) const noexcept;

    protected:
        core::short_string m_name;

        bool        m_is_visible;
        bool        m_is_enabled;
        h_alignment m_h_align;
        v_alignment m_v_align;
        math::vec2  m_border_box_desired_size;
        math::vec2  m_border_box_min_size;
        math::vec2  m_border_box_max_size;
        thickness4  m_padding;
        thickness4  m_border;
        thickness4  m_margin;
        aabb2       m_border_box;

        core::unique_ptr<basic_layouter> m_layouter;

    private:
        // Cache of the layout. The answer of measure() depends on the offered space, the work
        // of arrange() on the given rectangle, so each cache stores the input it was made for.
        math::vec2 m_desired_size;  ///< Answer of the last measure().
        math::vec2 m_measured_for;  ///< Space offered in the last measure().
        aabb2      m_arranged_for;  ///< Rectangle given in the last arrange().
        bool       m_measure_valid; ///< m_desired_size can be reused.
        bool       m_arrange_valid; ///< The children are already placed for m_arranged_for.
    };

} // namespace tavros::ui
