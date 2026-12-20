#pragma once

#include <tavros/core/string.hpp>
#include <tavros/core/noncopyable.hpp>
#include <tavros/core/nonmovable.hpp>
#include <tavros/core/memory/memory.hpp>

namespace tavros::system
{

    class platform_clipboard;
    class platform_application;

    /**
     * @brief Access to the system clipboard.
     */
    class clipboard : core::noncopyable, core::nonmovable
    {
        friend class platform_application;

    public:
        ~clipboard();

        /**
         * @brief Reads text from the clipboard.
         * @param out Receives the text. Cleared on failure.
         * @return true if the clipboard contained text and it was read.
         *         false if there is no text or an error occurred.
         */
        bool get_text(core::string& out);

        /**
         * @brief Replaces the clipboard content with the given text.
         * @return true on success.
         */
        bool set_text(core::string_view text);

    private:
        clipboard();

        core::unique_ptr<platform_clipboard> m_impl;
    };

} // namespace tavros::system
