#pragma once

#include <tavros/core/string.hpp>
#include <tavros/core/string_view.hpp>
#include <functional>

namespace tavros::system
{

    /// Access to the system clipboard, UTF-8
    struct text_clipboard
    {
        std::function<core::string()>          read;
        std::function<void(core::string_view)> write;
    };

    text_clipboard make_clipboard();

} // namespace tavros::system
