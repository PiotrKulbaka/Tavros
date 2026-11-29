#include <tavros/system/clipboard.hpp>

#include <windows.h>

namespace tavros::system
{

    namespace
    {
        core::string read_clipboard()
        {
            std::string result;

            if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(GetActiveWindow())) {
                return result;
            }

            if (HANDLE handle = GetClipboardData(CF_UNICODETEXT)) {
                if (const auto* wide = static_cast<const wchar_t*>(GlobalLock(handle))) {
                    // The size includes the terminating zero
                    const int size = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
                    if (size > 1) {
                        result.resize(static_cast<size_t>(size));
                        WideCharToMultiByte(CP_UTF8, 0, wide, -1, result.data(), size, nullptr, nullptr);
                        result.pop_back();
                    }
                    GlobalUnlock(handle);
                }
            }

            CloseClipboard();
            return result;
        }

        void write_clipboard(std::string_view text)
        {
            const int source_size = static_cast<int>(text.size());
            const int size = source_size > 0 ? MultiByteToWideChar(CP_UTF8, 0, text.data(), source_size, nullptr, 0) : 0;

            HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (static_cast<size_t>(size) + 1) * sizeof(wchar_t));
            if (!memory) {
                return;
            }

            auto* wide = static_cast<wchar_t*>(GlobalLock(memory));
            if (!wide) {
                GlobalFree(memory);
                return;
            }

            if (size > 0) {
                MultiByteToWideChar(CP_UTF8, 0, text.data(), source_size, wide, size);
            }
            wide[size] = L'\0';
            GlobalUnlock(memory);

            if (!OpenClipboard(GetActiveWindow())) {
                GlobalFree(memory);
                return;
            }

            // On success the system owns the memory
            if (!EmptyClipboard() || !SetClipboardData(CF_UNICODETEXT, memory)) {
                GlobalFree(memory);
            }

            CloseClipboard();
        }
    } // namespace

    text_clipboard make_clipboard()
    {
        return {read_clipboard, write_clipboard};
    }

} // namespace tavros::system
