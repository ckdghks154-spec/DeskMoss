#pragma once

namespace DeskMoss {

struct WindowRect {
    int x, y, width, height;
};

class WindowWin32 {
public:
    static WindowRect GetTaskbarRect();
    static void SetupWindowStyles(void* windowHandle);
    static bool IsFullscreenRunning();
    static void ToggleMousePassthrough(void* windowHandle, bool passThrough);
};

} // namespace DeskMoss
