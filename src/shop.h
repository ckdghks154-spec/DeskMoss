#pragma once
#include <string>

namespace DeskMoss {

class ShopUI {
public:
    ShopUI();
    void Toggle();
    bool IsOpen() const;
    void SetOpen(bool open);

private:
    bool m_isOpen;
};

} // namespace DeskMoss
