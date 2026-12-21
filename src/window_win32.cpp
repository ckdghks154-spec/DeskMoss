#include "window_win32.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

namespace DeskMoss {

WindowRect WindowWin32::GetTaskbarRect() {
    APPBARDATA abd = { sizeof(APPBARDATA) };
    UINT uState = static_cast<UINT>(SHAppBarMessage(ABM_GETSTATE, &abd));
    
    // Default fallback to primary monitor bottom
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    
    RECT rc = { 0, screenHeight - 40, screenWidth, screenHeight };
    if (SHAppBarMessage(ABM_GETTASKBARPOS, &abd)) {
        rc = abd.rc;
    }
    return { rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top };
}

void WindowWin32::SetupWindowStyles(void* windowHandle) {
    if (!windowHandle) return;
    HWND hwnd = static_cast<HWND>(windowHandle);

    // Hide from Alt+Tab and taskbar, make tool window
    LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    exStyle |= WS_EX_TOOLWINDOW;
    SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
}

bool WindowWin32::IsFullscreenRunning() {
    // Check fullscreen D3D or presentation mode
    // Using simple foreground window check against screen bounds
    HWND hwndFG = GetForegroundWindow();
    if (!hwndFG) return false;

    HWND hwndDesktop = GetDesktopWindow();
    HWND hwndShell = GetShellWindow();
    if (hwndFG == hwndDesktop || hwndFG == hwndShell) return false;

    RECT rcWindow, rcScreen;
    GetWindowRect(hwndFG, &rcWindow);
    rcScreen.left = 0;
    rcScreen.top = 0;
    rcScreen.right = GetSystemMetrics(SM_CXSCREEN);
    rcScreen.bottom = GetSystemMetrics(SM_CYSCREEN);

    return (rcWindow.left <= rcScreen.left && rcWindow.top <= rcScreen.top &&
            rcWindow.right >= rcScreen.right && rcWindow.bottom >= rcScreen.bottom);
}

void WindowWin32::ToggleMousePassthrough(void* windowHandle, bool passThrough) {
    if (!windowHandle) return;
    HWND hwnd = static_cast<HWND>(windowHandle);
    LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    if (passThrough) {
        exStyle |= WS_EX_TRANSPARENT | WS_EX_LAYERED;
    } else {
        exStyle &= ~WS_EX_TRANSPARENT;
        exStyle |= WS_EX_LAYERED;
    }
    SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
}

} // namespace DeskMoss
