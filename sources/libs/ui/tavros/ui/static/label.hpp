#pragma once

#include <tavros/renderer/text/rich_text.hpp>
#include <tavros/ui/widget.hpp>
#include <tavros/ui/utils/text_edit.hpp>

namespace tavros::ui
{

    /**
     * @brief Static text.
     *
     * @details The text is built from the font settings and laid out only when something
     *          changed: the text, the font, the wrap width or the line alignment. The position
     *          of the text block inside the content box (text_alignment) is applied while drawing
     *          and never causes a new layout.
     *
     *          A change of the text, the font family, the font size or the word wrap invalidates
     *          the layout of the widget.
     */
    class label : public widget
    {
    public:
        label();
        ~label() noexcept override;

        /// @brief Sets the displayed text (UTF-8).
        void set_text(core::string_view str);

        /// @brief Returns the displayed text.
        core::string_view text() const noexcept;

        /// @brief Sets the number of visible text rows, zero means the height follows the text.
        void set_rows(int32 rows);

        /// @brief Returns the number of visible rows, zero means not set.
        int32 rows() const noexcept;

        /// @brief Sets the number of visible columns (font cells), zero means the width follows the text.
        void set_columns(int32 columns);

        /// @brief Returns the number of visible columns, zero means not set.
        int32 columns() const noexcept;

        /// @brief Sets the position of the text block inside the content box.
        void set_text_alignment(text_align align) noexcept;

        /// @brief Returns the position of the text block inside the content box.
        text_align text_alignment() const noexcept;

        /// @brief Sets the font family, the font is loaded on the next draw.
        void set_font_family(core::string_view family);

        /// @brief Returns the font family.
        core::string_view font_family() const noexcept;

        /// @brief Sets the font size in points.
        void set_font_size(float size) noexcept;

        /// @brief Returns the font size in points.
        float font_size() const noexcept;

        /// @brief Returns single line height
        float line_height() const noexcept;

        /// @brief Returns max signgle glyph width
        float cell_width() const noexcept;

        /// @brief Sets the text color.
        void set_font_color(math::color32 color) noexcept;

        /// @brief Returns the text color.
        math::color32 font_color() const noexcept;

        /// @brief Enables or disables word wrapping by the width of the content box.
        void set_word_wrap(bool enabled) noexcept;

        /// @brief Returns true if word wrapping is enabled.
        bool word_wrap() const noexcept;

        /// @brief Draw label
        void draw(ui_context& ctx, core::flags<visual_state> state) override;

    protected:
        /// @brief Measures the text: the wrap width is the width of the content box if word wrapping is enabled.
        math::vec2 measure_content(ui_context& ctx, math::vec2 content_avail) noexcept override;

        /// @brief Read only glyphs info
        const renderer::text_archetype& glyphs() const noexcept;

        /// @brief Read only lines info
        const renderer::text_lines_archetype& lines() const noexcept;

        /// @bridef In local UI units
        void set_origin_offset(math::vec2 offset) noexcept;

        /// @bridef IN local UI units
        math::vec2 origin_offset() const noexcept;

        /// @bridef In UI units
        aabb2 text_bounds() const noexcept;

        /// @bridef In UI units
        math::vec2 text_origin() const noexcept;

    protected:
        text_edit& editor() noexcept;

        const text_edit& editor() const noexcept;

        bool commit_edit(bool modified);

    private:
        using text_style = renderer::rich_text::text_style;

        /**
         * @brief Applies the changed font settings and rebuilds the glyphs if needed.
         * @return true if the glyphs were rebuilt in a way that changes the size of the text.
         */
        bool update_text(ui_context& ctx);

    private:
        // User settings
        core::short_string m_font_family;
        float              m_font_size;
        math::color32      m_font_color;
        text_align         m_text_align;
        bool               m_wrap_words;
        text_edit          m_edit;
        math::vec2         m_origin_offset;
        float              m_dpi_multiplier;
        int32              m_rows;
        int32              m_columns;

        // What must be rebuilt: the font and the glyphs.
        // The layout is cached inside rich_text.
        bool m_dirty_family;
        bool m_dirty_size;
        bool m_dirty_color;
        bool m_dirty_text;

        text_style          m_text_style;
        renderer::rich_text m_text;
    };

} // namespace tavros::ui
