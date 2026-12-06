#pragma once

#include <tavros/tef/schema.hpp>

namespace tavros::renderer
{

    struct font_desc
    {
        core::fixed_path path;
        core::string     family;
    };

} // namespace tavros::renderer

namespace tavros::tef
{
    template<>
    struct schema<tavros::renderer::font_desc>
    {
        static void serialize(node* n, const tavros::renderer::font_desc& in, core::diagnostics& ds) noexcept;
        static void deserialize(const node* n, tavros::renderer::font_desc& out, core::diagnostics& ds) noexcept;
    };
} // namespace tavros::tef
