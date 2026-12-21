#include "mossling.h"
#include <vector>
#include <cstdlib>

namespace DeskMoss {

MosslingManager::MosslingManager() {
    // Start with 1 mossling
    AddMossling();
}

void MosslingManager::AddMossling() {
    if (m_mosslings.size() < 12) {
        Mossling m;
        m.x = static_cast<float>(10 + (rand() % 100));
        m.y = 24.0f;
        m.speed = 15.0f;
        m.direction = (rand() % 2 == 0) ? 1 : -1;
        m.state = MosslingState::Walking;
        m.stateTimer = 3.0f;
        m.colorVariant = static_cast<int>(m_mosslings.size() % 4);
        m_mosslings.push_back(m);
    }
}

int MosslingManager::GetCount() const {
    return static_cast<int>(m_mosslings.size());
}

void MosslingManager::Update(float dt, bool isSleeping) {
    for (auto& m : m_mosslings) {
        if (isSleeping) {
            m.state = MosslingState::Sleeping;
            continue;
        }

        m.stateTimer -= dt;
        if (m.stateTimer <= 0.0f) {
            // Switch state
            int r = rand() % 3;
            if (r == 0) {
                m.state = MosslingState::Walking;
                m.direction = (rand() % 2 == 0) ? 1 : -1;
                m.stateTimer = 4.0f + static_cast<float>(rand() % 5);
            } else if (r == 1) {
                m.state = MosslingState::Resting;
                m.stateTimer = 2.0f + static_cast<float>(rand() % 4);
            } else {
                m.state = MosslingState::GatheringDew;
                m.stateTimer = 1.5f;
            }
        }

        if (m.state == MosslingState::Walking) {
            m.x += m.speed * m.direction * dt;
            if (m.x < 5.0f) { m.x = 5.0f; m.direction = 1; }
            if (m.x > 300.0f) { m.x = 300.0f; m.direction = -1; }
        }
    }
}

const std::vector<Mossling>& MosslingManager::GetMosslings() const {
    return m_mosslings;
}

} // namespace DeskMoss
