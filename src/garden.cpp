#include "garden.h"
#include "econ.h"

namespace DeskMoss {

Garden::Garden() : m_expansions(0), m_width(EconomyConfig::INITIAL_GARDEN_WIDTH) {
}

void Garden::Expand() {
    if (m_expansions < EconomyConfig::MAX_GARDEN_EXPANSIONS) {
        m_expansions++;
        m_width += EconomyConfig::EXPANSION_STEP;
    }
}

int Garden::GetWidth() const {
    return m_width;
}

int Garden::GetExpansionCount() const {
    return m_expansions;
}

bool Garden::AddDecoration(const std::string& id, int gridX) {
    for (const auto& d : m_decorations) {
        if (d.id == id) return false; // Already placed
    }
    m_decorations.push_back({ id, gridX });
    return true;
}

const std::vector<PlacedDecoration>& Garden::GetDecorations() const {
    return m_decorations;
}

} // namespace DeskMoss
