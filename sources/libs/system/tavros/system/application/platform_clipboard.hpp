#pragma once

#include <tavros/core/string.hpp>

namespace tavros::system
{

    class platform_clipboard
    {
    public:
        platform_clipboard();
        ~platform_clipboard();

        bool get_text(core::string& out);
        bool set_text(core::string_view text);

    private:
        void* m_hwnd = nullptr;
    };

} // namespace tavros::system
