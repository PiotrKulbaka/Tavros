#pragma once

#include <tavros/ui/widgets/base.hpp>
#include <tavros/ui/widgets/widget.hpp>

namespace tavros::ui
{

    class ui_context;

    class basic_layouter
    {
    public:
        virtual ~basic_layouter() = default;

        virtual math::vec2 measure(widget& self, ui_context& ctx, math::vec2 available_size) noexcept = 0;

        virtual math::vec2 arrange(widget& self, aabb2 content_bounds) noexcept = 0;
    };

} // namespace tavros::ui
