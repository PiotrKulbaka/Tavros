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
    tavros::core::logger  logger("window");
    constexpr const char* wnd_class_name = "AppClassWindow";

    LRESULT CALLBACK wnd_proc_window(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        if (auto* wnd = reinterpret_cast<tavros::system::win32::platform_window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA))) {
            return wnd->process_window_message(hWnd, uMsg, wParam, lParam);
        }
        // Does not log here to avoid spam, because some messages can be sent before GWLP_USERDATA is set
        // logger.warning("Event {} occurred but the window was not found.", wm_message_to_str(uMsg));
        return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }

    bool register_main_windowclass()
    {
        static WNDCLASSEXA wcex;
        static bool        is_class_registered = false;

        if (is_class_registered) {
            return true;
        }

        memset(&wcex, 0, sizeof(WNDCLASSEXA));
        wcex.cbSize = sizeof(WNDCLASSEXA);
        wcex.style = CS_DBLCLKS;
        wcex.lpfnWndProc = wnd_proc_window;
        wcex.hInstance = GetModuleHandle(nullptr);
        wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
        wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wcex.hbrBackground = (HBRUSH) COLOR_WINDOW;
        wcex.lpszMenuName = nullptr;
        wcex.lpszClassName = wnd_class_name;
        wcex.hIconSm = nullptr;

        if (!RegisterClassEx(&wcex)) {
            logger.error("Failed to register windowclass {}: ", tavros::system::last_win_error_str());
            return false;
        }
        logger.info("Registered window class {}", fmt::styled_text(wnd_class_name));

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
        char name[256];
        GetWindowText(hWnd, name, sizeof(name));

        // No need to remove raw input, it is removed automatically on window destruction
        // because remove_raw_inpput_mouse() will remove raw input for all windows (for this process)
        // remove_raw_inpput_mouse(hWnd);
        if (DestroyWindow(hWnd)) {
            ::logger.info("Window {} destroyed", fmt::styled_text(name));
        } else {
            ::logger.error("Failed to destroy window {}: {}", fmt::styled_text(name), tavros::system::last_win_error_str());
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

        auto hWnd = CreateWindowEx(
            WS_EX_ACCEPTFILES,
            wnd_class_name,
            name.data(),
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            nullptr,
            nullptr,
            GetModuleHandle(nullptr),
            nullptr
        );

        if (hWnd) {
            ::logger.info("Window {} created", fmt::styled_text(name));
            SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<uint64>(this));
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
        if (!SetWindowText(m_hWnd, text.data())) {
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
            AdjustWindowRect(&rect, GetWindowLong(m_hWnd, GWL_STYLE), FALSE);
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
            return 0;

        case WM_INPUT: {
            RAWINPUT raw;
            UINT     dwSize = sizeof(raw);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &raw, &dwSize, sizeof(RAWINPUTHEADER)) != dwSize) {
                ::logger.error("GetRawInputData does not return correct size");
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
                    return 0;
                }
            }
        } break;

        case WM_DROPFILES: {
            HDROP hDrop = reinterpret_cast<HDROP>(wParam);

            // The best way to store pointers to strings and the strings themselves
            // in the same block of memory. So, first we calculate the total size of the
            // strings and their number.
            // At the beginning of the memory block, null-terminated pointers to the
            // null-terminated strings will be stored, and at the end of the memory block,
            // the strings themselves.

            uint32 number = DragQueryFile(hDrop, 0xFFFFFFFF, nullptr, 0);
            size_t strings_size = 0; // Total size of null-terminated strings

                                     // Calculate the total size
            for (uint32 i = 0; i < number; ++i) {
                // Size of the string and +1 for a null symbol
                strings_size += DragQueryFile(hDrop, i, nullptr, 0) + 1;
            }

            // Size of the array of pointers and +1 for a last null pointer
            size_t strings_pointers_size = sizeof(char*) * (number + 1);
            size_t total_size = strings_size + strings_pointers_size;
            char*  mem_block = static_cast<char*>(malloc(total_size));

            const char** files = reinterpret_cast<const char**>(mem_block);
            char*        cur_str = mem_block + strings_pointers_size;

            // Filling strings
            auto remaining_size = strings_size;
            for (uint32 i = 0; i < number; ++i) {
                auto num_copied_chars = DragQueryFile(hDrop, i, cur_str, static_cast<UINT>(remaining_size)) + 1;
                files[i] = const_cast<const char*>(cur_str);
                remaining_size -= num_copied_chars;
                cur_str += num_copied_chars;
            }
            files[number] = nullptr;

            drop_event_args dargs = {.files = files};
            if (auto* c = m_cb_listener) {
                c->on_drop(dargs);
            }

            free(mem_block);
            DragFinish(hDrop);
        }
            return 0;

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
            margs = create_mouse_event_args(lParam, mouse_button::left);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_LBUTTONUP:
            margs = create_mouse_event_args(lParam, mouse_button::left);
            if (auto* c = m_cb_listener) {
                c->on_mouse_up(margs);
            }
            return 0;

        case WM_LBUTTONDBLCLK:
            margs = create_mouse_event_args(lParam, mouse_button::left, true);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_RBUTTONDOWN:
            margs = create_mouse_event_args(lParam, mouse_button::right);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_RBUTTONUP:
            margs = create_mouse_event_args(lParam, mouse_button::right);
            if (auto* c = m_cb_listener) {
                c->on_mouse_up(margs);
            }
            return 0;

        case WM_RBUTTONDBLCLK:
            margs = create_mouse_event_args(lParam, mouse_button::right, true);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_MBUTTONDOWN:
            margs = create_mouse_event_args(lParam, mouse_button::middle);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_MBUTTONUP:
            margs = create_mouse_event_args(lParam, mouse_button::middle);
            if (auto* c = m_cb_listener) {
                c->on_mouse_up(margs);
            }
            return 0;

        case WM_MBUTTONDBLCLK:
            margs = create_mouse_event_args(lParam, mouse_button::middle, true);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return 0;

        case WM_XBUTTONDOWN:
            margs = create_mouse_event_args(lParam, create_mouse_x_button(wParam));
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return TRUE;

        case WM_XBUTTONUP:
            margs = create_mouse_event_args(lParam, create_mouse_x_button(wParam));
            if (auto* c = m_cb_listener) {
                c->on_mouse_up(margs);
            }
            return TRUE;

        case WM_XBUTTONDBLCLK:
            margs = create_mouse_event_args(lParam, create_mouse_x_button(wParam), true);
            if (auto* c = m_cb_listener) {
                c->on_mouse_down(margs);
            }
            return TRUE;

        case WM_MOUSEWHEEL:
            margs = create_mouse_event_args(lParam, mouse_button::none, false, GET_WHEEL_DELTA_WPARAM(wParam));
            if (auto* c = m_cb_listener) {
                c->on_mouse_wheel(margs);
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

        case WM_DPICHANGED:
            m_dpi = static_cast<float>(LOWORD(wParam));
            if (auto* c = m_cb_listener) {
                dpi_event_args e{m_dpi};
                c->on_dpi_changed(e);
            }
            return 0;
        }

        return DefWindowProc(m_hWnd, uMsg, wParam, lParam);
    }

} // namespace tavros::system::win32
