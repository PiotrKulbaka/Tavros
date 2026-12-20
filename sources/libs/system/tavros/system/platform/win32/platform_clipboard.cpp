// win32/platform_clipboard.cpp
#include <tavros/system/application/platform_clipboard.hpp>

#include <tavros/core/logger/logger.hpp>

#include <windows.h>
#include <climits>
#include <cwchar>

namespace
{
    tavros::core::logger logger("clipboard");

    constexpr const wchar_t* k_window_class = L"TavrosClipboardWindow";

    // The clipboard is often briefly held by another process
    constexpr int   k_open_attempts = 5;
    constexpr DWORD k_open_retry_delay_ms = 2;

    LRESULT CALLBACK clipboard_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
    {
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    /// OpenClipboard / CloseClipboard with retries
    class clipboard_guard
    {
    public:
        explicit clipboard_guard(HWND owner)
        {
            for (int i = 0; i < k_open_attempts; ++i) {
                if (OpenClipboard(owner)) {
                    m_opened = true;
                    return;
                }
                Sleep(k_open_retry_delay_ms);
            }
        }

        ~clipboard_guard()
        {
            if (m_opened) {
                CloseClipboard();
            }
        }

        clipboard_guard(const clipboard_guard&) = delete;
        clipboard_guard& operator=(const clipboard_guard&) = delete;

        explicit operator bool() const noexcept
        {
            return m_opened;
        }

    private:
        bool m_opened = false;
    };

    /// GlobalLock / GlobalUnlock
    class global_lock
    {
    public:
        explicit global_lock(HGLOBAL handle)
            : m_handle(handle)
            , m_ptr(handle ? GlobalLock(handle) : nullptr)
        {
        }

        ~global_lock()
        {
            if (m_ptr) {
                GlobalUnlock(m_handle);
            }
        }

        global_lock(const global_lock&) = delete;
        global_lock& operator=(const global_lock&) = delete;

        void* get() const noexcept
        {
            return m_ptr;
        }

    private:
        HGLOBAL m_handle;
        void*   m_ptr;
    };
} // namespace

namespace tavros::system
{

    platform_clipboard::platform_clipboard()
    {
        HINSTANCE instance = GetModuleHandleW(nullptr);

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = clipboard_wnd_proc;
        wc.hInstance = instance;
        wc.lpszClassName = k_window_class;

        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            ::logger.error("Failed to register clipboard window class (error {})", GetLastError());
            return;
        }

        // Message-only window: never shown, not enumerated, only owns the clipboard
        HWND hwnd = CreateWindowExW(
            0, k_window_class, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr
        );
        if (!hwnd) {
            ::logger.error("Failed to create clipboard window (error {})", GetLastError());
            return;
        }

        m_hwnd = hwnd;
    }

    platform_clipboard::~platform_clipboard()
    {
        if (m_hwnd) {
            DestroyWindow(static_cast<HWND>(m_hwnd));
        }
        UnregisterClassW(k_window_class, GetModuleHandleW(nullptr));
    }

    bool platform_clipboard::get_text(core::string& out)
    {
        out.clear();

        // Not an error: the clipboard simply holds something else
        if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
            return false;
        }

        clipboard_guard guard(static_cast<HWND>(m_hwnd));
        if (!guard) {
            ::logger.error("Failed to read clipboard: unable to open it (error {})", GetLastError());
            return false;
        }

        HANDLE handle = GetClipboardData(CF_UNICODETEXT);
        if (!handle) {
            ::logger.error("Failed to read clipboard: GetClipboardData failed (error {})", GetLastError());
            return false;
        }

        global_lock lock(handle);
        const auto* wide = static_cast<const wchar_t*>(lock.get());
        if (!wide) {
            ::logger.error("Failed to read clipboard: GlobalLock failed (error {})", GetLastError());
            return false;
        }

        // Do not trust the terminator: bound the length by the block size
        const size_t max_chars = GlobalSize(handle) / sizeof(wchar_t);
        const size_t wide_len = wcsnlen(wide, max_chars);
        if (wide_len == 0) {
            return true; // empty text
        }
        if (wide_len > static_cast<size_t>(INT_MAX)) {
            ::logger.error("Failed to read clipboard: text is too large");
            return false;
        }

        const int size = WideCharToMultiByte(
            CP_UTF8, 0, wide, static_cast<int>(wide_len), nullptr, 0, nullptr, nullptr
        );
        if (size <= 0) {
            ::logger.error("Failed to read clipboard: UTF-16 to UTF-8 conversion failed (error {})", GetLastError());
            return false;
        }

        out.resize(static_cast<size_t>(size));
        WideCharToMultiByte(
            CP_UTF8, 0, wide, static_cast<int>(wide_len), out.data(), size, nullptr, nullptr
        );
        return true;
    }

    bool platform_clipboard::set_text(core::string_view text)
    {
        if (text.size() > static_cast<size_t>(INT_MAX)) {
            ::logger.error("Failed to write clipboard: text is too large");
            return false;
        }

        const int source_size = static_cast<int>(text.size());
        int       size = 0;
        if (source_size > 0) {
            size = MultiByteToWideChar(CP_UTF8, 0, text.data(), source_size, nullptr, 0);
            if (size <= 0) {
                ::logger.error("Failed to write clipboard: UTF-8 to UTF-16 conversion failed (error {})", GetLastError());
                return false;
            }
        }

        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (static_cast<size_t>(size) + 1) * sizeof(wchar_t));
        if (!memory) {
            ::logger.error("Failed to write clipboard: out of memory");
            return false;
        }

        {
            global_lock lock(memory);
            auto*       wide = static_cast<wchar_t*>(lock.get());
            if (!wide) {
                GlobalFree(memory);
                ::logger.error("Failed to write clipboard: GlobalLock failed (error {})", GetLastError());
                return false;
            }

            if (size > 0) {
                MultiByteToWideChar(CP_UTF8, 0, text.data(), source_size, wide, size);
            }
            wide[size] = L'\0';
        } // unlocked here, before handing the memory to the system

        clipboard_guard guard(static_cast<HWND>(m_hwnd));
        if (!guard) {
            GlobalFree(memory);
            ::logger.error("Failed to write clipboard: unable to open it (error {})", GetLastError());
            return false;
        }

        if (!EmptyClipboard()) {
            GlobalFree(memory);
            ::logger.error("Failed to write clipboard: EmptyClipboard failed (error {})", GetLastError());
            return false;
        }

        // On success the system owns the memory
        if (!SetClipboardData(CF_UNICODETEXT, memory)) {
            GlobalFree(memory);
            ::logger.error("Failed to write clipboard: SetClipboardData failed (error {})", GetLastError());
            return false;
        }

        return true;
    }

} // namespace tavros::system
