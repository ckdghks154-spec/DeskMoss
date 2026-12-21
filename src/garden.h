#pragma once
#include <vector>
#include <string>

namespace DeskMoss {

struct PlacedDecoration {
    std::string id;
    int gridX;
};

class Garden {
public:
    Garden();

    void Expand();
    int GetWidth() const;
    int GetExpansionCount() const;

    bool AddDecoration(const std::string& id, int gridX);
    const std::vector<PlacedDecoration>& GetDecorations() const;

private:
    int m_expansions;
    int m_width;
    std::vector<PlacedDecoration> m_decorations;
};

} // namespace DeskMoss
