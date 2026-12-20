// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================


#include "overlay.hpp"
#include "fonts.h"
#include "font_geist.h"
#include "ui/theme.hpp"
#include "model_preview.hpp"

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static Overlay* g_overlay = nullptr;
static ImGuiContext* g_esp_ctx = nullptr;
static ImGuiContext* g_menu_ctx = nullptr;

static HWND find_discord_overlay_window() {
    const wchar_t* classes[] = { L"Discord_Overlay", L"Chrome_WidgetWin_0" };
    for (int i = 0; i < 2; i++) {
        HWND hwnd = FindWindowW(classes[i], nullptr);
        if (!hwnd) continue;
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (!pid) continue;
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!proc) continue;
        wchar_t exe[MAX_PATH];
        DWORD sz = MAX_PATH;
        BOOL ok = QueryFullProcessImageNameW(proc, 0, exe, &sz);
        CloseHandle(proc);
        if (ok) {
            wchar_t* name = wcsrchr(exe, L'\\');
            if (name && wcsstr(name, L"DiscordOverlay")) return hwnd;
        }
    }
    return nullptr;
}

static void adopt_discord_overlay(HWND our_window) {
    HWND discord = find_discord_overlay_window();
    if (!discord) return;
    SetWindowLongPtrW(our_window, GWLP_HWNDPARENT, (LONG_PTR)discord);
    LONG_PTR ex = GetWindowLongPtrW(our_window, GWL_EXSTYLE);
    ex &= ~WS_EX_APPWINDOW;
    ex |= WS_EX_TOOLWINDOW;
    SetWindowLongPtrW(our_window, GWL_EXSTYLE, ex);
    SetWindowPos(our_window, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void setup_imgui_style() {
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark(&style);

    style.WindowRounding = 8.f;
    style.ChildRounding = 6.f;
    style.FrameRounding = 5.f;
    style.GrabRounding = 5.f;
    style.PopupRounding = 6.f;
    style.ScrollbarRounding = 6.f;
    style.ScrollbarSize = 12.f;
    style.TabRounding = 6.f;
    style.WindowTitleAlign = ImVec2(0.02f, 0.5f);
    style.FramePadding = ImVec2(10.f, 5.f);
    style.ItemSpacing = ImVec2(8.f, 6.f);
    style.ItemInnerSpacing = ImVec2(6.f, 4.f);
    style.WindowPadding = ImVec2(14.f, 12.f);
    style.WindowBorderSize = 1.f;
    style.ChildBorderSize = 1.f;
    style.FrameBorderSize = 0.f;
    style.SeparatorTextBorderSize = 2.f;
    style.SeparatorTextAlign = ImVec2(0.02f, 0.5f);
    style.SeparatorTextPadding = ImVec2(16.f, 4.f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                  = ImVec4(0.94f, 0.93f, 0.94f, 1.f);
    c[ImGuiCol_TextDisabled]          = ImVec4(0.56f, 0.54f, 0.57f, 1.f);
    c[ImGuiCol_WindowBg]              = ImVec4(0.043f, 0.043f, 0.051f, 0.98f);
    c[ImGuiCol_ChildBg]               = ImVec4(0.055f, 0.055f, 0.065f, 1.f);
    c[ImGuiCol_PopupBg]               = ImVec4(0.058f, 0.057f, 0.068f, 0.99f);
    c[ImGuiCol_Border]                = ImVec4(0.160f, 0.150f, 0.165f, 1.f);
    c[ImGuiCol_BorderShadow]          = ImVec4(0.f, 0.f, 0.f, 0.f);
    c[ImGuiCol_FrameBg]               = ImVec4(0.083f, 0.081f, 0.094f, 1.f);
    c[ImGuiCol_FrameBgHovered]        = ImVec4(0.125f, 0.120f, 0.138f, 1.f);
    c[ImGuiCol_FrameBgActive]         = ImVec4(0.165f, 0.155f, 0.180f, 1.f);
    c[ImGuiCol_TitleBg]               = ImVec4(0.048f, 0.047f, 0.056f, 1.f);
    c[ImGuiCol_TitleBgActive]         = ImVec4(0.075f, 0.070f, 0.082f, 1.f);
    c[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.048f, 0.047f, 0.056f, 0.8f);
    c[ImGuiCol_MenuBarBg]             = ImVec4(0.062f, 0.060f, 0.072f, 1.f);
    c[ImGuiCol_ScrollbarBg]           = ImVec4(0.035f, 0.034f, 0.040f, 0.55f);
    c[ImGuiCol_ScrollbarGrab]         = ImVec4(0.200f, 0.190f, 0.210f, 1.f);
    c[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.270f, 0.250f, 0.280f, 1.f);
    c[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.360f, 0.320f, 0.350f, 1.f);
    c[ImGuiCol_CheckMark]             = ImVec4(0.960f, 0.230f, 0.290f, 1.f);
    c[ImGuiCol_SliderGrab]            = ImVec4(0.850f, 0.180f, 0.240f, 1.f);
    c[ImGuiCol_SliderGrabActive]      = ImVec4(0.990f, 0.320f, 0.380f, 1.f);
    c[ImGuiCol_Button]                = ImVec4(0.240f, 0.080f, 0.100f, 1.f);
    c[ImGuiCol_ButtonHovered]         = ImVec4(0.380f, 0.110f, 0.140f, 1.f);
    c[ImGuiCol_ButtonActive]          = ImVec4(0.560f, 0.150f, 0.190f, 1.f);
    c[ImGuiCol_Header]                = ImVec4(0.260f, 0.080f, 0.105f, 1.f);
    c[ImGuiCol_HeaderHovered]         = ImVec4(0.360f, 0.105f, 0.135f, 1.f);
    c[ImGuiCol_HeaderActive]          = ImVec4(0.480f, 0.130f, 0.165f, 1.f);
    c[ImGuiCol_Separator]             = ImVec4(0.150f, 0.142f, 0.158f, 1.f);
    c[ImGuiCol_SeparatorHovered]      = ImVec4(0.620f, 0.190f, 0.230f, 1.f);
    c[ImGuiCol_SeparatorActive]       = ImVec4(0.880f, 0.240f, 0.300f, 1.f);
    c[ImGuiCol_ResizeGrip]            = ImVec4(0.560f, 0.150f, 0.190f, 0.25f);
    c[ImGuiCol_ResizeGripHovered]     = ImVec4(0.760f, 0.200f, 0.250f, 0.67f);
    c[ImGuiCol_ResizeGripActive]      = ImVec4(0.950f, 0.280f, 0.340f, 0.95f);
    c[ImGuiCol_Tab]                   = ImVec4(0.062f, 0.060f, 0.072f, 1.f);
    c[ImGuiCol_TabHovered]            = ImVec4(0.320f, 0.095f, 0.125f, 1.f);
    c[ImGuiCol_TabSelected]           = ImVec4(0.240f, 0.080f, 0.100f, 1.f);
    c[ImGuiCol_TabSelectedOverline]   = ImVec4(0.960f, 0.230f, 0.290f, 1.f);
    c[ImGuiCol_TabDimmed]             = ImVec4(0.050f, 0.049f, 0.058f, 1.f);
    c[ImGuiCol_TabDimmedSelected]     = ImVec4(0.100f, 0.070f, 0.082f, 1.f);
    c[ImGuiCol_TableHeaderBg]         = ImVec4(0.085f, 0.082f, 0.095f, 1.f);
    c[ImGuiCol_TableBorderStrong]     = ImVec4(0.185f, 0.175f, 0.195f, 1.f);
    c[ImGuiCol_TableBorderLight]      = ImVec4(0.130f, 0.124f, 0.140f, 1.f);
    c[ImGuiCol_TableRowBgAlt]         = ImVec4(1.f, 1.f, 1.f, 0.02f);
    c[ImGuiCol_TextSelectedBg]        = ImVec4(0.900f, 0.240f, 0.300f, 0.35f);
    c[ImGuiCol_DragDropTarget]        = ImVec4(0.990f, 0.300f, 0.360f, 0.90f);
    c[ImGuiCol_NavCursor]             = ImVec4(0.960f, 0.230f, 0.290f, 1.f);
    c[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.020f, 0.019f, 0.024f, 0.60f);
}

static LRESULT forward_to_imgui(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, ImGuiContext* ctx) {
    if (!ctx) return 0;
    ImGuiContext* prev = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ctx);
    LRESULT handled = ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp);
    ImGui::SetCurrentContext(prev);
    return handled;
}

static bool  g_radar_active   = false;
static bool  g_radar_dragging = false;
static float g_radar_x        = 0.f;
static float g_radar_y        = 24.f;
static float g_radar_w        = 180.f;
static float g_radar_h        = 206.f;
static int   g_radar_sw       = 1920;
static int   g_radar_sh       = 1080;
static POINT g_radar_drag_off{ 0, 0 };

static bool point_in_radar(HWND hWnd, POINT screen_pt, POINT* out_client = nullptr) {
    POINT cp = screen_pt;
    ScreenToClient(hWnd, &cp);
    if (out_client) *out_client = cp;
    return cp.x >= (LONG)g_radar_x && cp.x <= (LONG)(g_radar_x + g_radar_w) &&
           cp.y >= (LONG)g_radar_y && cp.y <= (LONG)(g_radar_y + g_radar_h);
}

LRESULT WINAPI OverlayWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_NCHITTEST: {
        if (g_radar_active) {
            POINT sp{ (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
            if (g_radar_dragging || point_in_radar(hWnd, sp))
                return HTCLIENT;
        }
        return HTTRANSPARENT;
    }
    case WM_LBUTTONDOWN: {
        if (g_radar_active && (wParam & MK_LBUTTON)) {
            POINT cp{ (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
            if (cp.x >= (LONG)g_radar_x && cp.x <= (LONG)(g_radar_x + g_radar_w) &&
                cp.y >= (LONG)g_radar_y && cp.y <= (LONG)(g_radar_y + g_radar_h)) {
                g_radar_dragging = true;
                g_radar_drag_off = { cp.x - (LONG)g_radar_x, cp.y - (LONG)g_radar_y };
                SetCapture(hWnd);
                return 0;
            }
        }
        break;
    }
    case WM_MOUSEMOVE:
        if (g_radar_dragging) {
            if (!g_radar_active) {
                g_radar_dragging = false;
                ReleaseCapture();
                break;
            }
            POINT cp{ (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
            float nx = (float)(cp.x - g_radar_drag_off.x);
            float ny = (float)(cp.y - g_radar_drag_off.y);
            const float max_x = std::max(8.f, (float)g_radar_sw - g_radar_w - 8.f);
            const float max_y = std::max(8.f, (float)g_radar_sh - g_radar_h - 8.f);
            g_radar_x = std::max(8.f, std::min(max_x, nx));
            g_radar_y = std::max(8.f, std::min(max_y, ny));
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (g_radar_dragging) { g_radar_dragging = false; ReleaseCapture(); return 0; }
        break;
    case WM_CAPTURECHANGED:
        g_radar_dragging = false;
        break;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        return TRUE;
    case WM_SIZE:
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    if (forward_to_imgui(hWnd, msg, wParam, lParam, g_esp_ctx)) return 1;
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static bool g_menu_drag = false;
static POINT g_menu_drag_off{ 0, 0 };

LRESULT WINAPI MenuWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_NCHITTEST:

        return HTCLIENT;
    case WM_LBUTTONDOWN: {

        if (wParam & MK_LBUTTON) {
            POINT p{ (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
            RECT r{};
            GetClientRect(hWnd, &r);
            // Grip: the brand block and the empty header strip above the
            // tabs.  Everything below y=100 belongs to controls.
            const bool brand = (p.x >= 0 && p.x < 210 && p.y >= 0 && p.y < 96);
            const bool head  = (p.x >= 210 && p.x < r.right - 80 && p.y >= 0 && p.y < 56);
            if (brand || head) {
                g_menu_drag = true;
                g_menu_drag_off = p;
                SetCapture(hWnd);
                return 0;
            }
        }
        break;
    }
    case WM_MOUSEMOVE:
        if (g_menu_drag) {
            POINT cp{ (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
            ClientToScreen(hWnd, &cp);
            SetWindowPos(hWnd, nullptr, cp.x - g_menu_drag_off.x,
                         cp.y - g_menu_drag_off.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (g_menu_drag) { g_menu_drag = false; ReleaseCapture(); }
        break;
    case WM_CAPTURECHANGED:
        g_menu_drag = false;
        break;
    case WM_MOUSEACTIVATE:

        return MA_NOACTIVATE;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        return TRUE;
    case WM_SIZE:
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    }

    if (forward_to_imgui(hWnd, msg, wParam, lParam, g_menu_ctx)) return 1;
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool Overlay::create_device() {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_state.hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL level{};
    const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        levels, 2, D3D11_SDK_VERSION, &sd, &m_state.swap, &m_state.device, &level, &m_state.ctx);
    if (FAILED(hr)) return false;
    create_rtv();
    return true;
}

bool Overlay::create_menu_device() {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_state.menu_hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL level{};
    const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        levels, 2, D3D11_SDK_VERSION, &sd, &m_state.menu_swap, &m_state.menu_device,
        &level, &m_state.menu_ctx);
    if (FAILED(hr)) return false;
    create_menu_rtv();
    return true;
}

void Overlay::create_rtv() {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(m_state.swap->GetBuffer(0, IID_PPV_ARGS(&back))) && back) {
        m_state.device->CreateRenderTargetView(back, nullptr, &m_state.rtv);
        back->Release();
    }
}

void Overlay::create_menu_rtv() {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(m_state.menu_swap->GetBuffer(0, IID_PPV_ARGS(&back))) && back) {
        m_state.menu_device->CreateRenderTargetView(back, nullptr, &m_state.menu_rtv);
        back->Release();
    }
}

void Overlay::cleanup_rtv() { if (m_state.rtv) { m_state.rtv->Release(); m_state.rtv = nullptr; } }
void Overlay::cleanup_menu_rtv() { if (m_state.menu_rtv) { m_state.menu_rtv->Release(); m_state.menu_rtv = nullptr; } }

void Overlay::cleanup_device() {
    cleanup_rtv();
    if (m_state.swap) { m_state.swap->Release(); m_state.swap = nullptr; }
    if (m_state.ctx) { m_state.ctx->Release(); m_state.ctx = nullptr; }
    if (m_state.device) { m_state.device->Release(); m_state.device = nullptr; }
}

void Overlay::cleanup_menu_device() {
    cleanup_menu_rtv();
    if (m_state.menu_swap) { m_state.menu_swap->Release(); m_state.menu_swap = nullptr; }
    if (m_state.menu_ctx) { m_state.menu_ctx->Release(); m_state.menu_ctx = nullptr; }
    if (m_state.menu_device) { m_state.menu_device->Release(); m_state.menu_device = nullptr; }
}

void Overlay::update_window_pos() {
    if (!m_state.target) return;
    RECT r{};
    GetClientRect(m_state.target, &r);
    POINT tl{ 0, 0 };
    ClientToScreen(m_state.target, &tl);
    m_state.width = r.right - r.left;
    m_state.height = r.bottom - r.top;
    if (m_state.width <= 0 || m_state.height <= 0) return;

    if (m_last_tl.x == tl.x && m_last_tl.y == tl.y &&
        m_last_client.right == m_state.width && m_last_client.bottom == m_state.height)
        return;
    m_last_tl = tl;
    m_last_client = { 0, 0, m_state.width, m_state.height };
    MoveWindow(m_state.hwnd, tl.x, tl.y, m_state.width, m_state.height, TRUE);
}

void Overlay::apply_styles() {
    if (m_state.hwnd) {
        LONG ex = GetWindowLongW(m_state.hwnd, GWL_EXSTYLE);
        ex |= (WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT);
        SetWindowLongW(m_state.hwnd, GWL_EXSTYLE, ex);
        SetWindowPos(m_state.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    if (m_state.menu_hwnd) {
        LONG ex = GetWindowLongW(m_state.menu_hwnd, GWL_EXSTYLE);
        ex |= (WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
        ex &= ~WS_EX_TRANSPARENT;
        SetWindowLongW(m_state.menu_hwnd, GWL_EXSTYLE, ex);
        SetWindowPos(m_state.menu_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

bool Overlay::init(HWND target_window) {

    ImGui_ImplWin32_EnableDpiAwareness();

    g_overlay = this;
    m_state.target = target_window;

    RECT r{};
    GetWindowRect(target_window, &r);
    m_state.width = r.right - r.left;
    m_state.height = r.bottom - r.top;

    WNDCLASSEXW esp_class{ sizeof(esp_class), 0, OverlayWndProc, 0L, 0L,
        GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr, L"CheatEspOverlay", nullptr };
    RegisterClassExW(&esp_class);

    WNDCLASSEXW menu_class{ sizeof(menu_class), 0, MenuWndProc, 0L, 0L,
        GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr, L"CheatMenuWindow", nullptr };
    RegisterClassExW(&menu_class);

    m_state.hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
        esp_class.lpszClassName, L"", WS_POPUP,
        r.left, r.top, m_state.width, m_state.height,
        nullptr, nullptr, esp_class.hInstance, nullptr);
    if (!m_state.hwnd) return false;
    SetLayeredWindowAttributes(m_state.hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(m_state.hwnd, SW_SHOWNOACTIVATE);

    m_state.menu_hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        menu_class.lpszClassName, L"", WS_POPUP,
        r.left + 50, r.top + 70, 1060, 780,
        nullptr, nullptr, menu_class.hInstance, nullptr);
    if (!m_state.menu_hwnd) return false;
    SetLayeredWindowAttributes(m_state.menu_hwnd, RGB(0, 0, 0), 255, LWA_ALPHA);
    {
        MARGINS margins{ -1, -1, -1, -1 };
        DwmExtendFrameIntoClientArea(m_state.menu_hwnd, &margins);
    }
    ShowWindow(m_state.menu_hwnd, m_state.menu_open ? SW_SHOWNOACTIVATE : SW_HIDE);
    // Match the transition cache to the window state we just created, or the
    // first focus change is swallowed and the menu lingers over the desktop.
    m_last_menu_visible = m_state.menu_open;

    if (!create_device()) return false;
    if (!create_menu_device()) return false;
    model_preview::init(m_state.menu_device);

    m_esp_ctx = ImGui::CreateContext();
    g_esp_ctx = m_esp_ctx;
    ImGui::SetCurrentContext(m_esp_ctx);
    setup_imgui_style();

    {
        ImFontConfig fc;
        fc.FontDataOwnedByAtlas = false;
        ImGui::GetIO().Fonts->AddFontFromMemoryTTF((void*)Fonts::montserrat_bold,
                                                   Fonts::montserrat_bold_len, 14.0f, &fc);

        ImGui::GetIO().Fonts->AddFontFromMemoryTTF((void*)Fonts::montserrat_bold,
                                                   Fonts::montserrat_bold_len, 19.0f, &fc);
    }
    ImGui_ImplWin32_Init(m_state.hwnd);
    ImGui_ImplDX11_Init(m_state.device, m_state.ctx);

    m_menu_ctx = ImGui::CreateContext();
    g_menu_ctx = m_menu_ctx;
    ImGui::SetCurrentContext(m_menu_ctx);
    setup_imgui_style();
    {
        ImFontConfig fc;
        fc.FontDataOwnedByAtlas = false;
        fc.PixelSnapH = true;
        ImGuiIO& io = ImGui::GetIO();

        rui::fonts::body = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::geist_regular, Fonts::geist_regular_len, 15.0f, &fc);
        rui::fonts::caption = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::geist_regular, Fonts::geist_regular_len, 13.0f, &fc);
        rui::fonts::micro = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::geist_regular, Fonts::geist_regular_len, 10.5f, &fc);

        rui::fonts::caps = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::montserrat_bold, Fonts::montserrat_bold_len, 11.0f, &fc);
        rui::fonts::caps_big = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::montserrat_bold, Fonts::montserrat_bold_len, 15.0f, &fc);
        rui::fonts::title = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::montserrat_bold, Fonts::montserrat_bold_len, 20.0f, &fc);
        rui::fonts::display = io.Fonts->AddFontFromMemoryTTF(
            (void*)Fonts::montserrat_bold, Fonts::montserrat_bold_len, 26.0f, &fc);

        if (!rui::fonts::body)     rui::fonts::body = io.Fonts->AddFontDefault();
        if (!rui::fonts::caption)    rui::fonts::caption = rui::fonts::body;
        if (!rui::fonts::micro)    rui::fonts::micro = rui::fonts::caption;
        if (!rui::fonts::caps)     rui::fonts::caps = rui::fonts::caption;
        if (!rui::fonts::caps_big) rui::fonts::caps_big = rui::fonts::caps;
        if (!rui::fonts::title)    rui::fonts::title = rui::fonts::caps_big;
        if (!rui::fonts::display)  rui::fonts::display = rui::fonts::title;
    }
    ImGui_ImplWin32_Init(m_state.menu_hwnd);
    ImGui_ImplDX11_Init(m_state.menu_device, m_state.menu_ctx);

    apply_styles();

    adopt_discord_overlay(m_state.hwnd);
    adopt_discord_overlay(m_state.menu_hwnd);

    ImGui::SetCurrentContext(m_esp_ctx);
    return true;
}

void Overlay::shutdown() {
    if (m_menu_ctx) {
        ImGui::SetCurrentContext(m_menu_ctx);
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        m_menu_ctx = nullptr;
        g_menu_ctx = nullptr;
    }
    if (m_esp_ctx) {
        ImGui::SetCurrentContext(m_esp_ctx);
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        m_esp_ctx = nullptr;
        g_esp_ctx = nullptr;
    }

    model_preview::shutdown();
    cleanup_menu_device();
    cleanup_device();

    if (m_state.menu_hwnd) { DestroyWindow(m_state.menu_hwnd); m_state.menu_hwnd = nullptr; }
    if (m_state.hwnd) { DestroyWindow(m_state.hwnd); m_state.hwnd = nullptr; }
    g_overlay = nullptr;
}

bool Overlay::begin_frame() {
    MSG msg{};
    while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_QUIT) { m_state.running = false; return false; }
    }
    if (!m_state.running) return false;

    static bool toggle_down = false;
    bool toggle_now = ((GetAsyncKeyState(VK_INSERT) & 0x8000) != 0) ||
                      ((GetAsyncKeyState(VK_F2) & 0x8000) != 0);
    if (toggle_now && !toggle_down) {
        m_state.menu_open = !m_state.menu_open;
        if (m_state.menu_open) {
            ClipCursor(nullptr);
            ReleaseCapture();
        }
    }
    toggle_down = toggle_now;

    if (m_state.target && IsWindow(m_state.target)) update_window_pos();
    else { m_state.running = false; return false; }

    DWORD fg_pid = 0, game_pid = 0;
    HWND fg = GetForegroundWindow();
    if (fg) GetWindowThreadProcessId(fg, &fg_pid);
    if (m_state.target) GetWindowThreadProcessId(m_state.target, &game_pid);
    const DWORD self_pid = GetCurrentProcessId();
    const bool our_window = (fg && (fg == m_state.hwnd || fg == m_state.menu_hwnd));
    // Both the game and our own windows count as "in session".  The menu is a
    // no-activate tool window, but clicking it can still hand it the
    // foreground, and a stricter check then hid the whole overlay.
    const bool focused = our_window ||
                         (fg_pid != 0 && game_pid != 0 && fg_pid == game_pid) ||
                         (fg_pid != 0 && fg_pid == self_pid);
    m_focused = focused;
    m_state.game_foreground = focused;

    const bool esp_visible = focused;
    const bool menu_visible = focused && m_state.menu_open;
    if (esp_visible != m_last_esp_visible) {
        ShowWindow(m_state.hwnd, esp_visible ? SW_SHOWNOACTIVATE : SW_HIDE);
        m_last_esp_visible = esp_visible;
    }
    if (menu_visible != m_last_menu_visible) {
        ShowWindow(m_state.menu_hwnd, menu_visible ? SW_SHOWNOACTIVATE : SW_HIDE);
        m_last_menu_visible = menu_visible;
    }

    ImGui::SetCurrentContext(m_esp_ctx);
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    io.MouseDrawCursor = false;
    io.AddFocusEvent(focused);
    ImGui::NewFrame();
    return true;
}

void Overlay::begin_menu_frame() {
    if (!m_menu_ctx) return;
    ImGui::SetCurrentContext(m_menu_ctx);
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();

    ImGuiIO& io = ImGui::GetIO();
    io.MouseDrawCursor = false;

    if (m_focused && m_state.menu_open) {

        POINT p{};
        if (GetCursorPos(&p) && ScreenToClient(m_state.menu_hwnd, &p))
            io.AddMousePosEvent((float)p.x, (float)p.y);
        io.AddMouseButtonEvent(0, (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
        io.AddMouseButtonEvent(1, (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
        io.AddMouseButtonEvent(2, (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0);
        io.AddFocusEvent(true);
    } else {
        io.AddMouseButtonEvent(0, false);
        io.AddMouseButtonEvent(1, false);
        io.AddMouseButtonEvent(2, false);
        io.AddFocusEvent(m_focused);
        if (!m_focused) ImGui::ClearActiveID();
    }

    ImGui::NewFrame();
}

void Overlay::sync_radar(bool active, float& x, float& y, float w, float h, int screen_w, int screen_h) {
    g_radar_sw = screen_w > 0 ? screen_w : 1920;
    g_radar_sh = screen_h > 0 ? screen_h : 1080;
    g_radar_w  = w;
    g_radar_h  = h;

    if (x < 0.f && screen_w > 0) {
        x = std::max(8.f, (float)screen_w - w - 24.f);
    }
    const float max_x = std::max(8.f, (float)g_radar_sw - w - 8.f);
    const float max_y = std::max(8.f, (float)g_radar_sh - h - 8.f);

    if (g_radar_dragging && active) {
        x = std::max(8.f, std::min(max_x, g_radar_x));
        y = std::max(8.f, std::min(max_y, g_radar_y));
    } else {
        x = std::max(8.f, std::min(max_x, x));
        y = std::max(8.f, std::min(max_y, y));
        g_radar_x = x;
        g_radar_y = y;
    }

    const bool want_hit = active && m_focused;
    g_radar_active = want_hit;
    if (!want_hit && g_radar_dragging) {
        g_radar_dragging = false;
        ReleaseCapture();
    }

    if (want_hit != m_last_radar_active && m_state.hwnd) {
        m_last_radar_active = want_hit;
        LONG ex = GetWindowLongW(m_state.hwnd, GWL_EXSTYLE);
        if (want_hit) ex &= ~WS_EX_TRANSPARENT;
        else          ex |=  WS_EX_TRANSPARENT;
        SetWindowLongW(m_state.hwnd, GWL_EXSTYLE, ex);
        SetWindowPos(m_state.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        if (m_state.menu_hwnd) {
            SetWindowPos(m_state.menu_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        }
    }
}

bool Overlay::radar_dragging() const {
    return g_radar_dragging;
}

void Overlay::end_frame(D3DRenderFn d3d_cb, void* d3d_user) {

    if (m_menu_ctx) {
        ImGui::SetCurrentContext(m_menu_ctx);
        ImGui::Render();
        const bool menu_visible = m_state.menu_open && m_focused;
        if (menu_visible && m_state.menu_rtv && m_state.menu_ctx) {
            const float clear[4] = { 0.f, 0.f, 0.f, 0.f };
            m_state.menu_ctx->OMSetRenderTargets(1, &m_state.menu_rtv, nullptr);
            m_state.menu_ctx->ClearRenderTargetView(m_state.menu_rtv, clear);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            m_state.menu_swap->Present(0, 0);
        }
    }

    if (m_esp_ctx) {
        ImGui::SetCurrentContext(m_esp_ctx);
        ImGui::Render();
        if (m_focused && m_state.rtv && m_state.ctx) {
            const float clear[4] = { 0.f, 0.f, 0.f, 0.f };
            m_state.ctx->OMSetRenderTargets(1, &m_state.rtv, nullptr);
            m_state.ctx->ClearRenderTargetView(m_state.rtv, clear);
            if (d3d_cb) {
                d3d_cb(d3d_user, m_state.device, m_state.ctx, m_state.rtv, m_state.width, m_state.height);
                m_state.ctx->OMSetRenderTargets(1, &m_state.rtv, nullptr);
            }
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            m_state.swap->Present(0, 0);
        }
    }
}
