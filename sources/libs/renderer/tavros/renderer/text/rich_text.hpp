#pragma once

#include <tavros/assets/font/font_atlas.hpp>
#include <tavros/renderer/text/text_layouter.hpp>
#include <tavros/renderer/text/text_builder.hpp>
#include <tavros/renderer/text/text_line_breaker.hpp>
#include <tavros/renderer/components/all.hpp>

namespace tavros::renderer
{

    /// Per-glyph style data.
    struct glyph_style_c
    {
        math::color32 color;
    };

    /// Text archetype containing glyph data, layout information and per-glyph style.
    using text_archetype = core::basic_archetype<glyph_c, rect_layout_c, position2d_c, glyph_style_c>;

    /// Lines of the laid out text.
    using text_lines_archetype = core::basic_archetype<text_line_c>;

    /**
     * @brief Rich text container with formatting and layout support.
     *
     * @details The style is passed to every append_text() call, there is no hidden
     *          "current style". The layout parameters (line spacing, wrap width, alignment)
     *          apply to the whole text. The layout is computed lazily by layout() or text().
     */
    class rich_text
    {
    public:
        /// Style of an appended piece of text.
        struct text_style
        {
            const assets::font* font = nullptr;                ///< Font of the text, must not be nullptr.
            float               size = 12.0f;                  ///< Font size in pixels.
            math::color32       color = math::colors::k_white; ///< Glyph fill color.
        };

    public:
        /// @brief Constructs an empty rich text with default layout parameters.
        rich_text() noexcept;

        /// @brief Destroys the rich text object.
        ~rich_text() noexcept = default;

        /// @brief
        void set_default_text_style(text_style style) noexcept;

        /// @brief Sets the line spacing multiplier.
        void set_line_spacing(float spacing) noexcept;

        /// @brief Returns the line spacing multiplier.
        float line_spacing() const noexcept;

        /// @brief Sets the maximum line width used for word wrapping. (-1.0 - disable wrapping)
        void set_line_wrap_width(float width = -1.0f) noexcept;

        /// @brief Returns the maximum line width used for word wrapping. (-1.0 - wrapping is disabled)
        float line_wrap_width() const noexcept;

        /// @brief Sets the horizontal text alignment.
        void set_text_align(text_align align) noexcept;

        /// @brief Returns the horizontal text alignment.
        text_align alignment() const noexcept;

        /**
         * @brief Appends text with the given style.
         * @param str UTF-8 text to append.
         * @param style Style of the appended text, style.font must not be nullptr.
         */
        void append_text(core::string_view str, text_style style);

        /**
         * @brief Replaces the whole text.
         * @param str UTF-8 text.
         * @param style Style of the text, style.font must not be nullptr.
         * @details Equal to clear() followed by append_text().
         */
        void set_text(core::string_view str, text_style style);

        void set_text_color(math::color32 color) noexcept;

        /// @brief Removes all text and formatting data.
        void clear() noexcept;

        /// @brief Returns true if there are no glyphs.
        bool empty() const noexcept;

        /// @brief Returns the number of glyphs.
        size_t glyph_count() const noexcept;

        /// @brief Releases unused memory.
        void shrink_to_fit();

        /// @brief Returns true if the text or the layout parameters changed since the last layout().
        bool is_dirty() const noexcept;

        /**
         * @brief Computes the text layout if it is dirty.
         * @return Bounding box of the laid out text.
         */
        geometry::aabb2 layout(float snap_y = 1.0f) noexcept;

        /**
         * @brief Returns the bounding box of the last computed layout.
         * @note Does not recompute anything, the value is valid after layout() or text()
         *       and is outdated while is_dirty() is true.
         */
        const geometry::aabb2& bounds() const noexcept;

        /// @return Reference to the internal text archetype.
        const text_archetype& glyphs() const noexcept;

        /// @brief Returns the lines of the last computed layout.
        const text_lines_archetype& lines() const noexcept;

    private:
        text_archetype       m_glyphs;
        text_lines_archetype m_lines;
        bool                 m_dirty;         ///< The layout must be computed again.
        bool                 m_metrics_dirty; ///< Glyphs were added, their metrics are not resolved yet.
        text_align           m_text_align;
        float                m_line_wrap_width;
        float                m_line_spacing;
        float                m_snap_y;
        text_style           m_default_style;
        geometry::aabb2      m_aabb;
    };

} // namespace tavros::renderer
