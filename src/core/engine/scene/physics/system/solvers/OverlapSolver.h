#ifndef TOOMANYBLOCKS_OVERLAPSOLVER_H
#define TOOMANYBLOCKS_OVERLAPSOLVER_H

#include <vector>

#include "engine/scene/collider/Collider.h"
#include "engine/scene/physics/collision/ColliderPair.h"
#include "engine/scene/physics/collision/CollisionDetector.h"

class OverlapSolver {
private:
    CollisionDetector* m_collisionDetector;

    ColliderPairSet m_activeOverlaps;
    ColliderPairSet m_currentOverlaps;
    std::vector<OverlapEvent> m_pendingEvents;

    void findOverlaps(const ColliderPairSet& sweptOverlaps);

    void collectEvents(const ColliderPairSet& sweptOverlaps);

    void dispatchEvents();

public:
    OverlapSolver(CollisionDetector* detector);

    void solve(const ColliderPairSet& sweptOverlaps);

    void onColliderDestroyed(Collider* collider);
};

#endif
