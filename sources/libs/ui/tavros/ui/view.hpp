#pragma once

#include <tavros/ui/base.hpp>
#include <tavros/ui/ui_context.hpp>
#include <tavros/ui/visual/style.hpp>
#include <tavros/ui/input/events.hpp>
#include <tavros/core/math.hpp>

#include <tavros/core/containers/hierarchy.hpp>

namespace tavros::ui
{

    class root_view;
    class button_view;
    class radio_button_view;

    /**
     * @brief Base node of the UI hierarchy.
     *
     * Uses the **border-box** sizing model: primary dimensions (`size`, `min_size`, `max_size`,
     * and `m_border_box`) include both `border` and `padding`, while excluding `margin`.
     */
    class view : public core::hierarchy<view>
    {
    public:
        view(core::string_view name) noexcept;
        virtual ~view() noexcept;

        void set_visible(bool v) noexcept;
        bool is_visible() const noexcept;

        void set_enabled(bool e) noexcept;
        bool is_enabled() const noexcept;

        void set_focusable(bool enabled) noexcept;
        bool is_focusable() const noexcept;
        bool has_focus() const noexcept;

        void set_clickable(bool enabled) noexcept;
        bool is_clickable() const noexcept;
        bool is_clicked() const noexcept;

        /// The view and all its parents are visible
        bool is_shown() const noexcept;

        /// The view and all its parents are visible and enabled
        bool is_active() const noexcept;

        void              set_style(const base_style& style) noexcept;
        const base_style& style() const noexcept;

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

        void    set_border_radius(const radius4& radius) noexcept;
        radius4 border_radius() const noexcept;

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


        void    set_horizontal_alignment(h_align align) noexcept; // Self alignment
        h_align horizontal_alignment() const noexcept;            // Self alignment

        void    set_vertical_alignment(v_align align) noexcept;   // Self alignment
        v_align vertical_alignment() const noexcept;              // Self alignment

        /**
         * @brief Executes a full layout and visual state resolution pass down the subtree.
         */
        virtual void resolve(ui_context& ctx);

        /**
         * @brief First layout pass (Measure): computes the widget's desired size.
         * @param available_border_box_size Maximum space offered by the parent (including `border` and `padding`, excluding `margin`).
         * @return Desired size in `border_box` coordinates.
         */
        virtual math::vec2 measure(math::vec2 available_border_box_size) noexcept;

        /**
         * @brief Second layout pass (Arrange): assigns the final position and size to the widget.
         * @param border_box_bounds Final rectangle in UI/screen space (excluding `margin`).
         */
        virtual void arrange(aabb2 border_box_bounds) noexcept;

        /**
         * @brief Per-frame logic and animation update, traversed top-down.
         * @param dt Delta time in seconds.
         */
        virtual void update(float dt);

        /**
         * @brief Renders the widget and its children.
         * @note Standard traversal order: self (background/border/content) first, followed by children in z-order.
         */
        virtual void draw(ui_context& ctx);

        /**
         * @brief Tests whether a point lies within the interactive bounds of the widget.
         * @param pos Point in UI/screen space.
         * @return `true` if `pos` is inside `border_box` (respecting `border_radius` if overridden).
         */
        virtual bool hit_test(math::vec2 pos) const noexcept;

        virtual void on_focus_gained();
        virtual void on_focus_lost();

        // Input Events
        /** @brief Invoked when a mouse button is pressed while the pointer is over this view or captured by it. */
        virtual void on_mouse_down(const mouse_down_event_args&);

        /** @brief Invoked when the mouse pointer moves within this view or while captured by it. */
        virtual void on_mouse_move(const mouse_move_event_args&);

        /// @brief
        virtual void on_mouse_delta_move(const mouse_delta_move_event_args&);

        /** @brief Invoked when a mouse button is released over this view or while captured by it. */
        virtual void on_mouse_up(const mouse_up_event_args&);

        /// @brief
        virtual void on_mouse_click(const mouse_click_event_args&);

        /** @brief Invoked when the mouse wheel is scrolled while the pointer is over this view. */
        virtual void on_mouse_wheel(const mouse_wheel_event_args&);

        /// @brief
        virtual void on_mouse_capture_lost(const mouse_capture_lost_event_args&);

        /** @brief Invoked once when the mouse pointer enters `border_box` bounds (`m_is_entered` becomes `true`). */
        virtual void on_mouse_enter(const mouse_enter_event_args&);

        /** @brief Invoked once when the mouse pointer leaves `border_box` bounds (`m_is_entered` becomes `false`). */
        virtual void on_mouse_leave(const mouse_leave_event_args&);

        /** @brief Invoked when a keyboard key is pressed while this view holds input focus. */
        virtual void on_key_down(const keyboard_key_down_event_args&);

        /** @brief Invoked when a keyboard key is released while this view holds input focus. */
        virtual void on_key_up(const keyboard_key_up_event_args&);

        /** @brief Invoked when a character input event is generated while this view holds input focus. */
        virtual void on_key_press(const key_press_event_args&);


        virtual button_view*       as_button() noexcept;
        virtual radio_button_view* as_radio_button() noexcept
        {
            return nullptr;
        }

    protected:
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
        view_name  m_name;
        bool       m_is_focusable;
        bool       m_has_focus;
        bool       m_is_entered;
        bool       m_is_visible;
        bool       m_is_enabled;
        bool       m_is_clickable;
        bool       m_is_clicked;
        h_align    m_h_align;
        v_align    m_v_align;
        math::vec2 m_border_box_desired_size;
        math::vec2 m_border_box_min_size;
        math::vec2 m_border_box_max_size;
        thickness4 m_padding;
        thickness4 m_border;
        thickness4 m_margin;
        radius4    m_border_radius;
        aabb2      m_border_box;
        base_style m_style;
    };

} // namespace tavros::ui
