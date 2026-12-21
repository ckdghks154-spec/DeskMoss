#include "input_counter.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <chrono>

namespace DeskMoss {

InputCounter::InputCounter()
    : m_inputCount(0), m_lastInputTimestamp(0), m_hwnd(nullptr) {
}

InputCounter::~InputCounter() {
}

bool InputCounter::Initialize(void* hwnd) {
    m_hwnd = hwnd;
    if (!m_hwnd) return false;

    RAWINPUTDEVICE rid[2];
    // Mouse
    rid[0].usUsagePage = 0x01;
    rid[0].usUsage = 0x02;
    rid[0].dwFlags = RIDEV_INPUTSINK;
    rid[0].hwndTarget = static_cast<HWND>(m_hwnd);

    // Keyboard
    rid[1].usUsagePage = 0x01;
    rid[1].usUsage = 0x06;
    rid[1].dwFlags = RIDEV_INPUTSINK;
    rid[1].hwndTarget = static_cast<HWND>(m_hwnd);

    return RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE)) != FALSE;
}

void InputCounter::Update() {
    // Process messages or raw input events if dispatched via Window Proc
}

int InputCounter::GetAndResetInputCount() {
    int count = m_inputCount;
    m_inputCount = 0;
    return count;
}

bool InputCounter::HasRecentInput(int timeoutSeconds) {
    auto now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return (now - m_lastInputTimestamp) <= timeoutSeconds;
}

} // namespace DeskMoss
