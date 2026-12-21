#include "shop.h"

namespace DeskMoss {

ShopUI::ShopUI() : m_isOpen(false) {}

void ShopUI::Toggle() {
    m_isOpen = !m_isOpen;
}

bool ShopUI::IsOpen() const {
    return m_isOpen;
}

void ShopUI::SetOpen(bool open) {
    m_isOpen = open;
}

} // namespace DeskMoss
