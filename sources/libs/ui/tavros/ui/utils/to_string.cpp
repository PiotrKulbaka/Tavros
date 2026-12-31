#include <tavros/ui/utils/to_string.hpp>

namespace tavros::ui
{

    core::string_view to_string(orientation_axis v) noexcept
    {
        switch (v) {
        case orientation_axis::horizontal:
            return "horizontal";
        case orientation_axis::vertical:
            return "vertical";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(content_mode v) noexcept
    {
        switch (v) {
        case content_mode::fit:
            return "fit";
        case content_mode::fill:
            return "fill";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(alignment v) noexcept
    {
        switch (v) {
        case alignment::start:
            return "start";
        case alignment::center:
            return "center";
        case alignment::end:
            return "end";
        case alignment::stretch:
            return "stretch";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(content_flow v) noexcept
    {
        switch (v) {
        case content_flow::left_to_right:
            return "left_to_right";
        case content_flow::right_to_left:
            return "right_to_left";
        case content_flow::top_to_bottom:
            return "top_to_bottom";
        case content_flow::bottom_to_top:
            return "bottom_to_top";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(widget_capability v) noexcept
    {
        switch (v) {
        case widget_capability::pointer:
            return "pointer";
        case widget_capability::focus:
            return "focus";
        case widget_capability::command:
            return "command";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(icon_kind v) noexcept
    {
        switch (v) {
        case icon_kind::none:
            return "none";
        case icon_kind::check:
            return "check";
        case icon_kind::dash:
            return "dash";
        case icon_kind::dot:
            return "dot";
        case icon_kind::close:
            return "close";
        case icon_kind::plus:
            return "plus";
        case icon_kind::minus:
            return "minus";
        case icon_kind::arrow_up:
            return "arrow_up";
        case icon_kind::arrow_down:
            return "arrow_down";
        case icon_kind::arrow_left:
            return "arrow_left";
        case icon_kind::arrow_right:
            return "arrow_right";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(text_align v) noexcept
    {
        switch (v) {
        case text_align::left:
            return "left";
        case text_align::right:
            return "right";
        case text_align::center:
            return "center";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(accent_type v) noexcept
    {
        switch (v) {
        case accent_type::inherit:
            return "inherit";
        case accent_type::primary:
            return "primary";
        case accent_type::secondary:
            return "secondary";
        case accent_type::ghost:
            return "ghost";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(semantic_type v) noexcept
    {
        switch (v) {
        case semantic_type::inherit:
            return "inherit";
        case semantic_type::neutral:
            return "neutral";
        case semantic_type::success:
            return "success";
        case semantic_type::warning:
            return "warning";
        case semantic_type::danger:
            return "danger";
        }
        TAV_UNREACHABLE();
    }

    core::string_view to_string(surface_role v) noexcept
    {
        switch (v) {
        case surface_role::container:
            return "container";
        case surface_role::control:
            return "control";
        case surface_role::field:
            return "field";
        case surface_role::overlay:
            return "overlay";
        case surface_role::fill:
            return "fill";
        case surface_role::item:
            return "item";
        }
        TAV_UNREACHABLE();
    }

} // namespace tavros::ui
