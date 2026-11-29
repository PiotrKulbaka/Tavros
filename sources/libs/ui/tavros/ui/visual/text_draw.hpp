#pragma once

#include <tavros/renderer/text/rich_text.hpp>

namespace tavros::ui
{

    class ui_context;

    /**
     * @brief Draws an already laid out text with a soft shadow.
     * @param origin Top-left corner of the text layout space in UI coordinates.
     * @param color  Overrides per-glyph colors when set.
     * @note Does not touch the scissor stack.
     */
    void draw_text(ui_context& ctx, renderer::rich_text& text, math::vec2 origin, std::optional<math::color32> color = std::nullopt);

} // namespace tavros::ui
