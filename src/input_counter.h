#pragma once

namespace DeskMoss {

class InputCounter {
public:
    InputCounter();
    ~InputCounter();

    bool Initialize(void* hwnd);
    void Update();

    int GetAndResetInputCount();
    bool HasRecentInput(int timeoutSeconds = 300);

private:
    int m_inputCount;
    long long m_lastInputTimestamp;
    void* m_hwnd;
};

} // namespace DeskMoss
