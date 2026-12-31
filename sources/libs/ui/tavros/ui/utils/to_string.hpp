#pragma once

#include <tavros/ui/widgets/base.hpp>

namespace tavros::ui
{

    core::string_view to_string(orientation_axis v) noexcept;
    core::string_view to_string(content_mode v) noexcept;
    core::string_view to_string(alignment v) noexcept;
    core::string_view to_string(content_flow v) noexcept;
    core::string_view to_string(widget_capability v) noexcept;
    core::string_view to_string(icon_kind v) noexcept;
    core::string_view to_string(text_align v) noexcept;
    core::string_view to_string(accent_type v) noexcept;
    core::string_view to_string(semantic_type v) noexcept;
    core::string_view to_string(surface_role v) noexcept;

} // namespace tavros::ui
