#ifndef TOOMANYBLOCKS_CONTACTSOLVER_H
#define TOOMANYBLOCKS_CONTACTSOLVER_H

#include <vector>

#include "engine/scene/collider/Collider.h"
#include "engine/scene/physics/PhysicsBody.h"
#include "engine/scene/physics/collision/ActiveCollision.h"
#include "engine/scene/physics/collision/Collision.h"
#include "engine/scene/physics/collision/CollisionDetector.h"
#include "engine/scene/spatial/SpatialQueriable.h"

class Scene;

class ContactSolver {
private:
    CollisionDetector* m_collisionDetector;
    unsigned int m_maxSolveIterations;

    std::vector<ActiveCollision> m_activeCollisions;

    std::vector<Collider*> m_broadphaseCandidatesBuffer;

    void solvePositions(const std::vector<Collider*>& allColliders, Scene* scene);

    void solveVelocities();

public:
    ContactSolver(CollisionDetector* detector);

    inline unsigned int getMaxSolveIterations() const { return m_maxSolveIterations; }

    inline void setMaxSolveIterations(unsigned int maxIterations) { m_maxSolveIterations = maxIterations; }

    void solve(const std::vector<Collider*>& allColliders, Scene* scene);
};

#endif
