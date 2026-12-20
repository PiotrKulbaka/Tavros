#pragma once

#include <tavros/ui/static/panel.hpp>

namespace tavros::ui
{

    /// Direction of the line of a separator.
    enum class separator_orient : uint8
    {
        horizontal, ///< The line runs left to right, it divides the items above and below it.
        vertical,   ///< The line runs top to bottom, it divides the items on its left and right.
    };

    /**
     * @brief Static divider line with spaces around it.
     *
     * @details A panel: the background is the line. The line has a fixed thickness and fills the space
     *          that is offered along it. The space around the line (before and after it, across the line)
     *          is the margin of the widget, so use set_spacing() instead of set_margin().
     *
     * @note The length of the line is the space offered by the parent. A container whose size is
     *       made of its children and has no explicit size gets as wide as the space offered to it.
     */
    class separator : public panel
    {
    public:
        explicit separator(core::string_view name, separator_orient orient = separator_orient::horizontal) noexcept;
        ~separator() noexcept override = default;

        /// @brief Sets the direction of the line.
        void set_orientation(separator_orient orient) noexcept;

        /// @brief Returns the direction of the line.
        separator_orient orientation() const noexcept;

        /// @brief Sets the thickness of the line.
        void set_thickness(float thickness) noexcept;

        /// @brief Returns the thickness of the line.
        float thickness() const noexcept;

        /// @brief Sets the space before and after the line, across it.
        void set_spacing(float spacing) noexcept;

        /// @brief Returns the space before and after the line.
        float spacing() const noexcept;

        /// @brief Sets the color of the line.
        void set_color(math::color32 color) noexcept;

        /// @brief Returns the color of the line.
        math::color32 color() const noexcept;

        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    protected:
        /// @brief The line has no content of its own, but it fills the space that is offered along it.
        math::vec2 measure_content(ui_context& ctx, math::vec2 content_avail) noexcept override;

    private:
        /// @brief Applies the orientation, the thickness and the spacing to the size and the margin.
        void update_geometry() noexcept;

    private:
        separator_orient m_orient;
        float            m_thickness;
        float            m_spacing;
    };

} // namespace tavros::ui
