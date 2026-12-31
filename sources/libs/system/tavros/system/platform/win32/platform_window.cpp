#include <tavros/system/platform/win32/platform_window.hpp>

#include <tavros/core/logger/logger.hpp>
#include <tavros/core/debug/unreachable.hpp>
#include <tavros/system/platform/win32/utils.hpp>
#include <tavros/system/platform/win32/platform_application.hpp>
#include <tavros/system/window.hpp>

#include <Windowsx.h>
#include <CommCtrl.h>
#include <hidusage.h>

#pragma comment(linker, \
                "\"/manifestdependency:type='win32' \
    name='Microsoft.Windows.Common-Controls' \
    version='6.0.0.0' \
    processorArchitecture='*' \
    publicKeyToken='6595b64144ccf1df' \
    language='*'\"")

namespace
{
    tavros::core::logger     logger("window");
    constexpr const wchar_t* wnd_class_name = L"AppClassWindow";
    constexpr const char*    wnd_class_name_ascii = "AppClassWindow";

    std::wstring utf8_to_utf16(std::string_view str)
    {
        if (str.empty()) {
            return {};
        }

        const int size = MultiByteToWideChar(
            CP_UTF8, 0,
            str.data(), static_cast<int>(str.size()),
            nullptr, 0
        );

        if (size == 0) {
            return {};
        }

        std::wstring result(size, L'\0');

        MultiByteToWideChar(
            CP_UTF8, 0,
            str.data(), static_cast<int>(str.size()),
            result.data(), size
        );

        return result;
    }

    std::string utf16_to_utf8(std::wstring_view text)
    {
        if (text.empty()) {
            return {};
        }

        const int size = WideCharToMultiByte(
            CP_UTF8, WC_ERR_INVALID_CHARS,
            text.data(), static_cast<int>(text.size()),
            nullptr, 0, nullptr, nullptr
        );

        if (size <= 0) {
            return {};
        }

        std::string result(size, '\0');

        if (WideCharToMultiByte(
                CP_UTF8, WC_ERR_INVALID_CHARS,
                text.data(), static_cast<int>(text.size()),
                result.data(), size, nullptr, nullptr
            )
            != size) {
            return {};
        }

        return result;
    }

    LRESULT CALLBACK wnd_proc_window(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        if (auto* wnd = reinterpret_cast<tavros::system::win32::platform_window*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA))) {
            return wnd->process_window_message(hWnd, uMsg, wParam, lParam);
        }
        // Does not log here to avoid spam, because some messages can be sent before GWLP_USERDATA is set
        // logger.warning("Event {} occurred but the window was not found.", wm_message_to_str(uMsg));
        return DefWindowProcW(hWnd, uMsg, wParam, lParam);
    }

    bool register_main_windowclass()
    {
        static WNDCLASSEXW wcex;
        static bool        is_class_registered = false;

        if (is_class_registered) {
            return true;
        }

        memset(&wcex, 0, sizeof(WNDCLASSEXW));
        wcex.cbSize = sizeof(WNDCLASSEXW);
        wcex.style = CS_DBLCLKS;
        wcex.lpfnWndProc = wnd_proc_window;
        wcex.hInstance = GetModuleHandleW(nullptr);
        wcex.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
        wcex.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        wcex.hbrBackground = (HBRUSH) COLOR_WINDOW;
        wcex.lpszMenuName = nullptr;
        wcex.lpszClassName = wnd_class_name;
        wcex.hIconSm = nullptr;

        if (!RegisterClassExW(&wcex)) {
            logger.error("Failed to register windowclass {}: ", tavros::system::last_win_error_str());
            return false;
        }

        logger.info("Registered window class {}", fmt::styled_text(wnd_class_name_ascii));

        is_class_registered = true;
        return true;
    }

    void register_raw_inpput_mouse(HWND hWnd)
    {
        RAWINPUTDEVICE mouse;
        mouse.usUsagePage = HID_USAGE_PAGE_GENERIC;
        mouse.usUsage = HID_USAGE_GENERIC_MOUSE;
        mouse.dwFlags = 0;
        mouse.hwndTarget = hWnd;
        if (RegisterRawInputDevices(&mouse, 1, sizeof(mouse))) {
            // Don't log this, because it is not critical
            //::logger.debug("Registered mouse raw input");
        } else {
            ::logger.error("Failed to register mouse raw input: {}", tavros::system::last_win_error_str());
        }
    }

    void remove_raw_inpput_mouse(HWND hWnd)
    {
        RAWINPUTDEVICE mouse;
        mouse.usUsagePage = HID_USAGE_PAGE_GENERIC;
        mouse.usUsage = HID_USAGE_GENERIC_MOUSE;
        mouse.dwFlags = RIDEV_REMOVE;
        mouse.hwndTarget = nullptr; // if hwndTarget is hWnd, it will fail with ERROR

        ((void) hWnd);

        if (RegisterRawInputDevices(&mouse, 1, sizeof(mouse))) {
            // Don't log this, because it is not critical
            //::logger.debug("Remove raw input mouse: succeeded");
        } else {
            ::logger.error("Failed to remove raw input mouse: {}", tavros::system::last_win_error_str());
        }
    }

    void destroy_window(HWND hWnd)
    {
        wchar_t name[256]{};
        GetWindowTextW(hWnd, name, static_cast<int>(std::size(name)));

        const auto utf8_name = utf16_to_utf8(name);

        // No need to remove raw input, it is removed automatically on window destruction
        // because remove_raw_inpput_mouse() will remove raw input for all windows (for this process)
        // remove_raw_inpput_mouse(hWnd);
        if (DestroyWindow(hWnd)) {
            ::logger.info("Window {} destroyed", fmt::styled_text(utf8_name));
        } else {
            ::logger.error("Failed to destroy window {}: {}", fmt::styled_text(utf8_name), tavros::system::last_win_error_str());
        }
    }
} // namespace

namespace tavros::system
{
    tavros::core::unique_ptr<tavros::system::platform_window> tavros::system::platform_window::create(tavros::core::string_view name)
    {
        return tavros::core::make_unique<tavros::system::win32::platform_window>(name);
    }
} // namespace tavros::system

namespace tavros::system::win32
{

    platform_window::platform_window(tavros::core::string_view name)
        : m_hWnd(nullptr)
        , m_cb_listener(nullptr)
        , m_mouse_entered(false)
        , m_dpi(0.0f)
    {
        increase_windows_count();
        register_main_windowclass();

        const auto context = GetThreadDpiAwarenessContext();
        const auto awareness = GetAwarenessFromDpiAwarenessContext(context);
        if (awareness == DPI_AWARENESS_UNAWARE || awareness == DPI_AWARENESS_SYSTEM_AWARE) {
            SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        }

        const auto window_name_w = utf8_to_utf16(name);

        auto hWnd = CreateWindowExW(
            WS_EX_ACCEPTFILES,
            wnd_class_name,
            window_name_w.c_str(),
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            nullptr,
            nullptr,
            GetModuleHandleW(nullptr),
            nullptr
        );

        if (hWnd) {
            ::logger.info("Window {} created", fmt::styled_text(name));
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
            m_hWnd = hWnd;

            const UINT dpi = GetDpiForWindow(hWnd);
            m_dpi = static_cast<float>(dpi);
        } else {
            ::logger.error("Failed to create window {}", fmt::styled_text(name));
        }
    }

    platform_window::~platform_window()
    {
        if (m_hWnd) {
            destroy_window(m_hWnd);
        }
        decrease_windows_count();
    }

    void platform_window::set_text(tavros::core::string_view text)
    {
        const auto text_w = utf8_to_utf16(text);
        if (!SetWindowTextW(m_hWnd, text_w.c_str())) {
            ::logger.error("Failed to set window text: {}", last_win_error_str());
        }
    }

    void platform_window::set_state(window_state ws)
    {
        switch (ws) {
        case window_state::minimized:
            ShowWindow(m_hWnd, SW_MINIMIZE);
            break;
        case window_state::maximized:
            ShowWindow(m_hWnd, SW_MAXIMIZE);
            break;
        case window_state::normal:
            ShowWindow(m_hWnd, SW_NORMAL);
            break;
        default:
            TAV_UNREACHABLE();
            break;
        }
        UpdateWindow(m_hWnd);
    }

    window_state platform_window::get_state() const
    {
        if (IsIconic(m_hWnd)) {
            return window_state::minimized;
        }
        if (IsZoomed(m_hWnd)) {
            return window_state::maximized;
        }
        return window_state::normal;
    }

    void platform_window::set_position(int32 left, int32 top)
    {
        if (!SetWindowPos(m_hWnd, nullptr, left, top, 0, 0, SWP_NOSIZE | SWP_NOZORDER)) {
            ::logger.error("Failed to set window position: {}", last_win_error_str());
        }
    }

    math::ipoint2 platform_window::get_position() const
    {
        RECT rect;
        if (GetWindowRect(m_hWnd, &rect)) {
            POINT pt{.x = rect.left, .y = rect.top};
            HWND  parent = GetParent(m_hWnd);
            ScreenToClient(parent, &pt);
            return math::ipoint2(pt.x, pt.y);
        }
        ::logger.error("Failed to get window position: {}", last_win_error_str());
        return math::ipoint2();
    }

    void platform_window::set_size(int32 width, int32 height, bool client_rect)
    {
        if (client_rect) {
            RECT rect{.left = 0, .top = 0, .right = width, .bottom = height};
            AdjustWindowRect(&rect, GetWindowLongW(m_hWnd, GWL_STYLE), FALSE);
            if (!SetWindowPos(m_hWnd, nullptr, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER)) {
                ::logger.error("Failed to set client size: {}", last_win_error_str());
            }
        } else {
            if (!SetWindowPos(m_hWnd, nullptr, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER)) {
                ::logger.error("Failed to set window size: {}", last_win_error_str());
            }
        }
    }

    math::isize2 platform_window::get_size(bool client_rect) const
    {
        RECT rect;
        if (client_rect) {
            if (GetClientRect(m_hWnd, &rect)) {
                int32 width = rect.right - rect.left;
                int32 height = rect.bottom - rect.top;
                return math::isize2(width, height);
            }
            ::logger.error("Failed to get client size: {}", last_win_error_str());
        } else {
            if (GetWindowRect(m_hWnd, &rect)) {
                int32 width = rect.right - rect.left;
                int32 height = rect.bottom - rect.top;
                return math::isize2(width, height);
            }
            ::logger.error("Failed to get window size: {}", last_win_error_str());
        }
        return math::isize2();
    }

    float platform_window::dpi() const noexcept
    {
        return m_dpi;
    }

    float platform_window::scale() const noexcept
    {
        return m_dpi / static_cast<float>(USER_DEFAULT_SCREEN_DPI);
    }

    void platform_window::set_enabled(bool enable)
    {
        EnableWindow(m_hWnd, enable);
    }

    bool platform_window::is_enabled() const
    {
        return IsWindowEnabled(m_hWnd);
    }

    void platform_window::activate()
    {
        SetActiveWindow(m_hWnd);
        EnableWindow(m_hWnd, TRUE);
        UpdateWindow(m_hWnd);
        SetForegroundWindow(m_hWnd);
        SetFocus(m_hWnd);
    }

    void platform_window::show()
    {
        ShowWindow(m_hWnd, SW_SHOW);
        UpdateWindow(m_hWnd);
    }

    void platform_window::hide()
    {
        ShowWindow(m_hWnd, SW_HIDE);
    }

    void platform_window::close()
    {
        PostMessage(m_hWnd, WM_CLOSE, 0, 0);
    }

    void* platform_window::native_handle() const noexcept
    {
        return reinterpret_cast<void*>(m_hWnd);
    }

    void platform_window::set_events_listener(window* listener)
    {
        m_cb_listener = listener;
    }

    void platform_window::button_down(LPARAM lParam, mouse_button button, bool double_click)
    {
        SetCapture(m_hWnd);

        if (auto* c = m_cb_listener) {
            auto args = create_mouse_event_args(lParam, button, double_click);
            c->on_mouse_down(args);
        }
    }

    void platform_window::button_up(WPARAM wParam, LPARAM lParam, mouse_button button)
    {
        if (auto* c = m_cb_listener) {
            auto args = create_mouse_event_args(lParam, button);
            c->on_mouse_up(args);
        }

        constexpr WORD k_buttons = MK_LBUTTON | MK_RBUTTON | MK_MBUTTON | MK_XBUTTON1 | MK_XBUTTON2;
        if ((GET_KEYSTATE_WPARAM(wParam) & k_buttons) == 0) {
            ReleaseCapture();
        }
    }

    core::vector<core::string> platform_window::get_dropped_files(HDROP hDrop)
    {
        core::vector<core::string> paths;

        const UINT number = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        paths.reserve(number);

        for (UINT i = 0; i < number; ++i) {
            const UINT length = DragQueryFileW(hDrop, i, nullptr, 0);

            std::wstring wide_path(length + 1, L'\0');

            const UINT copied = DragQueryFileW(
                hDrop, i, wide_path.data(), static_cast<UINT>(wide_path.size())
            );

            if (copied == 0) {
                continue;
            }

            wide_path.resize(copied);

            const int utf8_length = WideCharToMultiByte(
                CP_UTF8, WC_ERR_INVALID_CHARS,
                wide_path.data(), static_cast<int>(wide_path.size()),
                nullptr, 0, nullptr, nullptr
            );

            if (utf8_length <= 0) {
                continue;
            }

            core::string path(utf8_length, '\0');

            const int converted = WideCharToMultiByte(
                CP_UTF8, WC_ERR_INVALID_CHARS,
                wide_path.data(), static_cast<int>(wide_path.size()),
                path.data(), utf8_length, nullptr, nullptr
            );

            if (converted == utf8_length) {
                paths.emplace_back(std::move(path));
            }
        }

        return paths;
    }

    LRESULT platform_window::process_window_message(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        move_event_args  mvargs;
        size_event_args  szargs;
        mouse_event_args margs;
        key_event_args   kargs;

        mouse_leave_event_args mleave;
        mouse_enter_event_args menter;

        ((void) hWnd);

        switch (uMsg) {
        case WM_CLOSE: {
            close_event_args args{.event_time_us = get_event_time_us(), .cancel = false};
            if (auto* c = m_cb_listener) {
                c->on_close(args);
            }
            if (!args.cancel) {
                return 0;
            }
        } break;

        case WM_ACTIVATE:
            if (LOWORD(wParam) == WA_INACTIVE) {
                remove_raw_inpput_mouse(m_hWnd);
                if (auto* c = m_cb_listener) {
                    c->on_deactivate();
                }
            } else {
                register_raw_inpput_mouse(m_hWnd);
                if (auto* c = m_cb_listener) {
                    c->on_activate();
                }
            }
            break;

        case WM_INPUT: {
            RAWINPUT raw;
            UINT     dwSize = sizeof(raw);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &raw, &dwSize, sizeof(RAWINPUTHEADER)) != dwSize) {
                ::logger.error("GetRawInputData does not return correct size");
                break;
            }

            if (raw.header.dwType == RIM_TYPEMOUSE) {
                RAWMOUSE& mouse = raw.data.mouse;
                if (mouse.usFlags == MOUSE_MOVE_RELATIVE && (mouse.lLastX != 0 || mouse.lLastY != 0)) {
                    margs = mouse_event_args{
                        .event_time_us = get_event_time_us(),
                        .button = mouse_button::none,
                        .is_double_click = false,
                        .is_relative_move = true,
                        .delta = 0,
                        .pos = math::point2(static_cast<float>(mouse.lLastX), static_cast<float>(mouse.lLastY))
                    };
                    if (auto* c = m_cb_listener) {
                        c->on_mouse_move(margs);
                    }
                    break;
                }
            }
        } break;

        case WM_DROPFILES: {
            HDROP hDrop = reinterpret_cast<HDROP>(wParam);

            auto paths = get_dropped_files(hDrop);

            core::vector<const char*> files;
            files.reserve(paths.size() + 1);

            for (const auto& path : paths) {
                files.push_back(path.c_str());
            }

            files.push_back(nullptr);

            drop_event_args dargs = {
                .files = files.data()
            };

            if (auto* c = m_cb_listener) {
                c->on_drop(dargs);
            }

            DragFinish(hDrop);
            return 0;
        }

        case WM_DESTROY:
            m_hWnd = nullptr;
            return 0;

        case WM_ERASEBKGND:
            return TRUE;

        case WM_MOVE:
            mvargs = {.event_time_us = get_event_time_us(), .pos = create_point2(lParam)};
            if (auto* c = m_cb_listener) {
                c->on_move(mvargs);
            }
            return 0;

        case WM_SIZE:
            szargs = {.event_time_us = get_event_time_us(), .size = create_size2(lParam)};
            if (auto* c = m_cb_listener) {
                c->on_resize(szargs);
            }
            return 0;

        case WM_MOUSEMOVE:
            if (!m_mouse_entered) {
                TRACKMOUSEEVENT tme{.cbSize = sizeof(tme), .dwFlags = TME_LEAVE | TME_HOVER, .hwndTrack = m_hWnd, .dwHoverTime = HOVER_DEFAULT};
                TrackMouseEvent(&tme);
                m_mouse_entered = true;

                if (auto* c = m_cb_listener) {
                    menter = {.event_time_us = get_event_time_us(), .pos = create_fpoint2(lParam)};
                    c->on_mouse_enter(menter);
                }
            }
            margs = create_mouse_event_args(lParam, mouse_button::none);
            if (auto* c = m_cb_listener) {
                c->on_mouse_move(margs);
            }
            return 0;

        case WM_MOUSELEAVE:
            mleave = {.event_time_us = get_event_time_us()};
            m_mouse_entered = false;
            if (auto* c = m_cb_listener) {
                c->on_mouse_leave(mleave);
            }
            return 0;

        case WM_LBUTTONDOWN:
            button_down(lParam, mouse_button::left);
            return 0;

        case WM_LBUTTONUP:
            button_up(wParam, lParam, mouse_button::left);
            return 0;

        case WM_LBUTTONDBLCLK:
            button_down(lParam, mouse_button::left, true);
            return 0;

        case WM_RBUTTONDOWN:
            button_down(lParam, mouse_button::right);
            return 0;

        case WM_RBUTTONUP:
            button_up(wParam, lParam, mouse_button::right);
            return 0;

        case WM_RBUTTONDBLCLK:
            button_down(lParam, mouse_button::right, true);
            return 0;

        case WM_MBUTTONDOWN:
            button_down(lParam, mouse_button::middle);
            return 0;

        case WM_MBUTTONUP:
            button_up(wParam, lParam, mouse_button::middle);
            return 0;

        case WM_MBUTTONDBLCLK:
            button_down(lParam, mouse_button::middle, true);
            return 0;

        case WM_XBUTTONDOWN:
            button_down(lParam, create_mouse_x_button(wParam));
            return TRUE;

        case WM_XBUTTONUP:
            button_up(wParam, lParam, create_mouse_x_button(wParam));
            return TRUE;

        case WM_XBUTTONDBLCLK:
            button_down(lParam, create_mouse_x_button(wParam), true);
            return TRUE;

        case WM_MOUSEWHEEL: {
            POINT pt{.x = GET_X_LPARAM(lParam), .y = GET_Y_LPARAM(lParam)};
            ScreenToClient(m_hWnd, &pt);
            margs = create_mouse_event_args(MAKELPARAM(pt.x, pt.y), mouse_button::none, false, GET_WHEEL_DELTA_WPARAM(wParam));
            if (auto* c = m_cb_listener) {
                c->on_mouse_wheel(margs);
            }
        }
            return 0;

        case WM_CAPTURECHANGED:
            if (reinterpret_cast<HWND>(lParam) != m_hWnd) {
                if (auto* c = m_cb_listener) {
                    mouse_capture_lost_event_args args{.event_time_us = get_event_time_us()};
                    c->on_mouse_capture_lost(args);
                }
            }
            return 0;

        case WM_SYSKEYDOWN:
            kargs = create_key_event_args(wParam, lParam);
            if (kargs.key == keyboard_key::k_F4) {
                close();
            } else {
                if (auto* c = m_cb_listener) {
                    c->on_key_down(kargs);
                }
            }
            return 0;

        case WM_SYSKEYUP:
            kargs = create_key_event_args(wParam, lParam);
            if (auto* c = m_cb_listener) {
                c->on_key_up(kargs);
            }
            return 0;

        case WM_KEYDOWN:
            kargs = create_key_event_args(wParam, lParam);
            if (auto* c = m_cb_listener) {
                c->on_key_down(kargs);
            }
            return 0;

        case WM_KEYUP:
            kargs = create_key_event_args(wParam, lParam);
            if (auto* c = m_cb_listener) {
                c->on_key_up(kargs);
            }
            return 0;

        case WM_CHAR:
            kargs = create_char_event_args(wParam, lParam);
            if (auto* c = m_cb_listener) {
                c->on_key_press(kargs);
            }
            return 0;

        case WM_DPICHANGED: {
            m_dpi = static_cast<float>(HIWORD(wParam));

            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(
                hWnd,
                nullptr,
                suggested->left,
                suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE
            );

            if (auto* c = m_cb_listener) {
                dpi_event_args e{
                    .event_time_us = get_event_time_us(),
                    .dpi = m_dpi,
                    .scale = scale()
                };
                c->on_dpi_changed(e);
            }
        }
            return 0;
        }

        return DefWindowProcW(m_hWnd, uMsg, wParam, lParam);
    }

} // namespace tavros::system::win32
