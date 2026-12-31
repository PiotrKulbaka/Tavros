#pragma once

#include <tavros/ui/widgets/base.hpp>
#include <tavros/ui/ui_context.hpp>
#include <tavros/ui/input/events.hpp>
#include <tavros/ui/layout/layouter.hpp>
#include <tavros/core/math.hpp>
#include <tavros/core/flags.hpp>

#include <tavros/core/containers/hierarchy.hpp>

namespace tavros::ui
{

    /**
     * @brief Placement of an overlay relative to the bounds of its parent.
     * @details position = parent.min + parent.size * anchor + offset - size * pivot
     */
    struct overlay_placement
    {
        math::vec2 anchor{0.0f, 0.0f}; // Point of the parent, 0..1
        math::vec2 pivot{0.0f, 0.0f};  // Own point that is put there, 0..1
        math::vec2 offset{0.0f, 0.0f};
        uint32     layer = 0;          // Drawn and hit tested above the lower layers
    };

    /**
     * @brief Base node of the UI hierarchy.
     *
     * @details Sizes (`size`, `min_size`, `max_size`, `bounds`) include the `padding`
     *          and exclude the `margin`.
     */
    class widget : public core::hierarchy<widget>
    {
    public:
        explicit widget() noexcept;
        virtual ~widget() noexcept = default;

        void set_name(core::string_view name);

        core::string_view name() const noexcept;

        void set_accent(accent_type a) noexcept;

        accent_type accent() const noexcept;

        void set_semantic(semantic_type s) noexcept;

        semantic_type semantic() const noexcept;

        // ---------------- Visibility and enabling ----------------

        /// @brief Sets the own visibility flag. A hidden widget and its subtree are not drawn and receive no input.
        void set_visible(bool v) noexcept;

        /// @brief Returns the own visibility flag, parents are not considered. See is_shown().
        bool is_visible() const noexcept;

        /// @brief Sets the own enabled flag. A disabled widget and its subtree are drawn but receive no input.
        void set_enabled(bool e) noexcept;

        /// @brief Returns the own enabled flag, parents are not considered. See is_active().
        bool is_enabled() const noexcept;

        /// @brief Returns true if the widget and all its parents are visible.
        bool is_shown() const noexcept;

        /// @brief Returns true if the widget and all its parents are visible and enabled.
        bool is_active() const noexcept;

        // ---------------- Overlay ----------------

        /**
         * @brief Makes the widget an overlay, or moves it if it already is one.
         * @details An overlay does not take place in the layout of its parent. It keeps the parent
         *          for everything else: update, events, enabled state.
         */
        void set_overlay(const overlay_placement& placement) noexcept;

        /// @brief Returns the widget to the layout of the parent.
        void reset_overlay() noexcept;

        bool is_overlay() const noexcept;

        const overlay_placement& overlay() const noexcept;

        /// @brief True if the parent and its layouter have to measure and arrange the widget.
        bool in_layout() const noexcept;

        /**
         * @brief Measures and arranges an overlay. Called by the root after the arrange() of the parent.
         * @param window Rectangle of the whole UI.
         */
        void arrange_overlay(aabb2 window);

        // ---------------- Size constraints ----------------

        /// @brief Sets the explicit size, zero on an axis means "by content".
        void set_size(math::vec2 size) noexcept;

        /// @brief Returns the explicit size.
        math::vec2 size() const noexcept;

        /// @brief Sets the minimum size.
        void set_min_size(math::vec2 min_size) noexcept;

        /// @brief Returns the minimum size.
        math::vec2 min_size() const noexcept;

        /// @brief Sets the maximum size.
        void set_max_size(math::vec2 max_size) noexcept;

        /// @brief Returns the maximum size.
        math::vec2 max_size() const noexcept;

        // ---------------- Spacing ----------------

        /// @brief Sets the space outside the widget.
        void set_margin(const thickness4& margin) noexcept;

        /// @brief Returns the space outside the widget.
        thickness4 margin() const noexcept;

        /// @brief Sets the space between the bounds and the content.
        void set_padding(const thickness4& padding) noexcept;

        /// @brief Returns the space between the bounds and the content.
        thickness4 padding() const noexcept;

        // ---------------- Boxes ----------------

        /// @brief Returns the bounds expanded by the margin. Used by containers for spacing.
        aabb2 margin_box() const noexcept;

        /// @brief Returns the rectangle of the widget: includes the padding, excludes the margin.
        aabb2 bounds() const noexcept;

        /// @brief Returns the area for the content and the children: the bounds without the padding.
        aabb2 content_box() const noexcept;

        // ---------------- Alignment ----------------

        /// @brief Sets the horizontal alignment of the widget inside its parent.
        void set_horizontal_alignment(alignment align) noexcept;

        /// @brief Returns the horizontal alignment of the widget inside its parent.
        alignment horizontal_alignment() const noexcept;

        /// @brief Sets the vertical alignment of the widget inside its parent.
        void set_vertical_alignment(alignment align) noexcept;

        /// @brief Returns the vertical alignment of the widget inside its parent.
        alignment vertical_alignment() const noexcept;

        // ---------------- Layout ----------------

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
         * @details Goes from the widget up to the root: each of them has to measure and arrange again.
         *          The setters of the size, margin, padding, alignment, visibility and layouter call
         *          it themselves. A derived widget calls it when something that changes its content size
         *          is changed (the text of a label, the image of a picture).
         */
        void invalidate_layout() noexcept;


        /**
         * @brief Returns the answer of the last measure().
         * @return Desired size in `bounds` coordinates, margin is not included. Valid after measure().
         * @note This is not size(): size() is the explicit size set by the user, it is only one of the inputs of measure().
         */
        math::vec2 desired_size() const noexcept;


        virtual void on_update(update_context& ctx);

        /**
         * @brief Measures the own content of the widget, without padding and children.
         * @param ctx UI context.
         * @param content_avail Space offered to the content (padding already subtracted).
         * @return Size that the own content needs, {0, 0} by default.
         * @details A widget with its own content (label, image) overrides it. The children are measured
         *          by measure() itself, the result is the biggest of the two sizes.
         */
        virtual math::vec2 measure_content(math::vec2 content_avail);

        virtual void arrange_content(math::vec2 final_size);

        /**
         * @brief Renders the widget itself, the children are drawn by the root.
         * @param ctx UI context.
         * @param state Visual state of the widget.
         * @note Standard traversal order: self first, followed by children in z-order.
         */
        virtual void on_draw(draw_context& ctx, visual_state state) const;

        /**
         * @brief Tests whether a point lies within the interactive area of the widget.
         * @param pos Point in UI space.
         * @return True if `pos` is inside `bounds()`.
         */
        virtual bool hit_test(math::vec2 pos) const noexcept;


        /// @brief Tells whether the widget takes part in the given kind of input routing. False by default.
        virtual bool supports(widget_capability capability) const noexcept;

        // ---------------- Mouse events ----------------

        /// @brief A mouse button is pressed over the widget or while it holds the capture. Return true to capture the mouse.
        virtual bool on_mouse_down(const mouse_down_event_args&);

        /// @brief The pointer moves over the widget or while it holds the capture.
        virtual bool on_mouse_move(const mouse_move_event_args&);

        /// @brief The pointer moves by a delta, without a position.
        virtual bool on_mouse_delta_move(const mouse_delta_move_event_args&);

        /// @brief A mouse button is released over the widget or while it holds the capture.
        virtual bool on_mouse_up(const mouse_up_event_args&);

        /// @brief A button is pressed and released over the widget.
        virtual bool on_mouse_click(const mouse_click_event_args&);

        /// @brief The wheel is scrolled while the pointer is over the widget.
        virtual bool on_mouse_wheel(const mouse_wheel_event_args&);

        /// @brief The widget lost the mouse capture before the buttons were released.
        virtual void on_mouse_capture_lost(const mouse_capture_lost_event_args&);

        /// @brief The pointer entered the widget.
        virtual void on_mouse_enter(const mouse_enter_event_args&);

        /// @brief The pointer left the widget.
        virtual void on_mouse_leave(const mouse_leave_event_args&);

        // ---------------- Focus and keyboard events ----------------

        /// @brief The widget received the keyboard focus.
        virtual void on_focus_gained();

        /// @brief The widget lost the keyboard focus.
        virtual void on_focus_lost();

        /// @brief A key is pressed while the widget or its child holds the focus.
        virtual bool on_key_down(const keyboard_key_down_event_args&);

        /// @brief A key is released while the widget or its child holds the focus.
        virtual bool on_key_up(const keyboard_key_up_event_args&);

        /// @brief A character is typed while the widget or its child holds the focus.
        virtual bool on_key_press(const key_press_event_args&);

        // ---------------- Commands ----------------

        /**
         * @brief A system command (copy, paste, ...) for the focused widget or its parents.
         * @return True if the widget handled the command.
         */
        virtual bool on_command(const command_event_args&);

        /// @brief Shifts the content and the children: positive values move them left and up.
        void       set_content_offset(math::vec2 offset) noexcept;
        math::vec2 content_offset() const noexcept;

    public:
        void update(update_context& ctx);

        /**
         * @brief First layout pass (Measure): computes the desired size of the widget.
         * @param ctx UI context.
         * @param available Maximum space offered by the parent (padding included, margin excluded).
         * @return Desired size in `bounds` coordinates.
         * @details The answer is cached: if the same space is offered again and the layout is not
         *          invalidated, the whole subtree is skipped.
         */
        math::vec2 measure(math::vec2 available);

        /**
         * @brief Second layout pass (Arrange): assigns the final rectangle to the widget and places its children.
         * @param final_bounds Final rectangle in UI space (margin excluded).
         * @details Skipped together with the whole subtree if the same rectangle is given again
         *          and the layout is not invalidated.
         */
        void arrange(aabb2 final_bounds);

        /// Visual state for children
        virtual visual_state resolve_visual_state(visual_state inherited) const noexcept;

    protected:
        void invalidate_arrange() noexcept;

        /// @brief Clamps a size to the minimum (at least the padding) and maximum size.
        math::vec2 limit_size(math::vec2 size) const noexcept;

        /**
         * @brief Computes the space available for the content during the measure pass.
         * @param available Space offered by the parent.
         * @return The offered space capped by the explicit size (on axes where it is set),
         *         without the padding and clamped to the size limits.
         */
        math::vec2 resolve_content_avail(math::vec2 available) const noexcept;

        /**
         * @brief Resolves the desired size from the measured content.
         * @param content_size Size required by the own content or the children.
         * @return The explicit size on axes where it is set, otherwise `content_size + padding`, clamped by limit_size().
         */
        math::vec2 resolve_desired_size(math::vec2 content_size) const noexcept;

        /// @brief Rectangle in which the children are placed.
        virtual aabb2 children_area() const noexcept;

        float snap_size() const noexcept;

    protected:
        using layouter_t = core::unique_ptr<basic_layouter>;
        core::short_string m_name;
        accent_type        m_accent;
        semantic_type      m_semantic;
        bool               m_is_visible; // Own visibility flag.
        bool               m_is_enabled; // Own enabled flag.
        alignment          m_h_align;    // Alignment inside the parent.
        alignment          m_v_align;    // Alignment inside the parent.
        math::vec2         m_size;       // Explicit size, zero on an axis means "by content".
        math::vec2         m_min_size;   // Size limit min.
        math::vec2         m_max_size;   // Size limit max.
        thickness4         m_padding;    // Space between the bounds and the content.
        thickness4         m_margin;     // Space outside the bounds.
        aabb2              m_bounds;     // Rectangle assigned by the last arrange().
        layouter_t         m_layouter;   // Placer of the children, nullptr for the simple layout.

    private:
        math::vec2 m_desired_size;   // Answer of the last measure().
        math::vec2 m_measured_for;   // Space offered in the last measure().
        math::vec2 m_content_offset; //
        aabb2      m_arranged_for;   // Rectangle given in the last arrange().
        bool       m_measure_valid;  // True if m_desired_size can be reused.
        bool       m_arrange_valid;  // True if the children are already placed for m_arranged_for.
        float      m_snap_size;

        overlay_placement m_overlay;
        bool              m_is_overlay = false;
    };

} // namespace tavros::ui
