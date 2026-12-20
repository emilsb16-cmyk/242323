// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <windows.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <string>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")

struct ImGuiContext;

struct OverlayState {
    HWND hwnd = nullptr;
    HWND menu_hwnd = nullptr;
    HWND target = nullptr;
    int width = 0;
    int height = 0;
    bool menu_open = true;
    bool running = true;

    bool click_through = true;

    bool game_foreground = false;

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* swap = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;

    ID3D11Device* menu_device = nullptr;
    ID3D11DeviceContext* menu_ctx = nullptr;
    IDXGISwapChain* menu_swap = nullptr;
    ID3D11RenderTargetView* menu_rtv = nullptr;
};

class Overlay {
public:
    bool init(HWND target_window);
    void shutdown();
    bool begin_frame();
    void begin_menu_frame();
    using D3DRenderFn = void(*)(void* user, ID3D11Device* dev, ID3D11DeviceContext* ctx,
                                ID3D11RenderTargetView* rtv, int w, int h);
    void end_frame(D3DRenderFn d3d_cb = nullptr, void* d3d_user = nullptr);
    void sync_radar(bool active, float& x, float& y, float w, float h, int screen_w, int screen_h);
    bool radar_dragging() const;
    void toggle_menu() { m_state.menu_open = !m_state.menu_open; }
    OverlayState& state() { return m_state; }
    const OverlayState& state() const { return m_state; }

    bool input_allowed() const { return m_state.game_foreground && m_state.menu_open; }

private:
    bool create_device();
    bool create_menu_device();
    void cleanup_device();
    void cleanup_menu_device();
    void create_rtv();
    void create_menu_rtv();
    void cleanup_rtv();
    void cleanup_menu_rtv();
    void update_window_pos();
    void apply_styles();

    OverlayState m_state{};
    ImGuiContext* m_esp_ctx = nullptr;
    ImGuiContext* m_menu_ctx = nullptr;
    bool m_focused = false;
    bool m_last_esp_visible = false;
    bool m_last_menu_visible = false;
    bool m_last_radar_active = false;
    POINT m_last_tl{ -1, -1 };
    RECT m_last_client{ -1, -1, -1, -1 };
};

LRESULT WINAPI OverlayWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT WINAPI MenuWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
