#include <tavros/system/clipboard.hpp>

#include <tavros/system/application/platform_clipboard.hpp>

namespace tavros::system
{

    clipboard::clipboard()
        : m_impl(core::make_unique<platform_clipboard>())
    {
    }

    clipboard::~clipboard() = default;

    bool clipboard::get_text(core::string& out)
    {
        return m_impl->get_text(out);
    }

    bool clipboard::set_text(core::string_view text)
    {
        return m_impl->set_text(text);
    }

} // namespace tavros::system
