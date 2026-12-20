#pragma once

#include <tavros/ui/base.hpp>

namespace tavros::ui
{

    class basic_layouter
    {
    public:
        virtual ~basic_layouter() = default;

        virtual math::vec2 measure(widget& self, ui_context& ctx, math::vec2 available_size) noexcept = 0;

        virtual math::vec2 arrange(widget& self, aabb2 content_bounds) noexcept = 0;
    };

} // namespace tavros::ui
