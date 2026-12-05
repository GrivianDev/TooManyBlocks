#include "OverlapSolver.h"

void OverlapSolver::findOverlaps(const ColliderPairSet& sweptOverlaps) {
    // Every pair overlapping at the end of the step must have touched during it,
    // so only the swept pairs need to be checked against the final positions.
    for (const ColliderPair& pair : sweptOverlaps) {
        if (!m_collisionDetector->collide(pair.a, pair.b).hit) continue;

        m_currentOverlaps.insert(pair);
    }
}

void OverlapSolver::collectEvents(const ColliderPairSet& sweptOverlaps) {
    for (const ColliderPair& pair : sweptOverlaps) {
        if (m_activeOverlaps.find(pair) != m_activeOverlaps.end()) continue;

        m_pendingEvents.push_back({pair.a, pair.b, OverlapEventType::Begin});

        // Passed through within the step
        if (m_currentOverlaps.find(pair) == m_currentOverlaps.end()) {
            m_pendingEvents.push_back({pair.a, pair.b, OverlapEventType::End});
        }
    }

    for (const ColliderPair& pair : m_activeOverlaps) {
        if (m_currentOverlaps.find(pair) != m_currentOverlaps.end()) continue;

        m_pendingEvents.push_back({pair.a, pair.b, OverlapEventType::End});
    }

    std::swap(m_activeOverlaps, m_currentOverlaps);
    m_currentOverlaps.clear();
}

void OverlapSolver::dispatchEvents() {
    for (size_t i = 0; i < m_pendingEvents.size(); i++) {
        Collider* self = m_pendingEvents[i].self;
        Collider* other = m_pendingEvents[i].other;
        OverlapEventType type = m_pendingEvents[i].type;

        if (self == nullptr || other == nullptr) continue;

        self->notifyObservers({self, other, type});

        // One of both got destroyed by an observer
        if (m_pendingEvents[i].self == nullptr || m_pendingEvents[i].other == nullptr) continue;

        other->notifyObservers({other, self, type});
    }
    m_pendingEvents.clear();
}

OverlapSolver::OverlapSolver(CollisionDetector* detector) : m_collisionDetector(detector) {}

void OverlapSolver::solve(const ColliderPairSet& sweptOverlaps) {
    findOverlaps(sweptOverlaps);
    collectEvents(sweptOverlaps);
    dispatchEvents();
}

void OverlapSolver::onColliderDestroyed(Collider* collider) {
    for (OverlapEvent& event : m_pendingEvents) {
        if (event.self == collider || event.other == collider) {
            event.self = nullptr;
            event.other = nullptr;
        }
    }

    std::vector<Collider*> survivors;

    for (auto it = m_activeOverlaps.begin(); it != m_activeOverlaps.end();) {
        if (it->a != collider && it->b != collider) {
            ++it;
            continue;
        }

        survivors.push_back(it->a == collider ? it->b : it->a);
        it = m_activeOverlaps.erase(it);
    }

    // Notify after erasing, observers may destroy further colliders and reenter here.
    // Notifying immediately is fine since the destroyed collider is still alive at this point.
    for (Collider* survivor : survivors) {
        survivor->notifyObservers({survivor, collider, OverlapEventType::End});
    }
}
