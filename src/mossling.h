#pragma once

namespace DeskMoss {

enum class MosslingState {
    Walking,
    Resting,
    GatheringDew,
    Sleeping
};

struct Mossling {
    float x;
    float y;
    float speed;
    int direction; // 1 or -1
    MosslingState state;
    float stateTimer;
    int colorVariant;
};

class MosslingManager {
public:
    MosslingManager();

    void AddMossling();
    int GetCount() const;
    void Update(float dt, bool isSleeping);
    const std::vector<Mossling>& GetMosslings() const;

private:
    std::vector<Mossling> m_mosslings;
};

} // namespace DeskMoss
