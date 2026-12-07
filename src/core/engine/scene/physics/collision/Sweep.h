#ifndef TOOMANYBLOCKS_SWEEP_H
#define TOOMANYBLOCKS_SWEEP_H

#include <vector>

#include "engine/scene/physics/collision/Collision.h"

// Conventions
// - normal points from B towards A on collision
// - penetration is non-negative
// - position is a representative contact point
// - hit == false means no collision within the supplied tolerance
// - A tolerance-based contact has zero penetration

struct SweepResult {
    bool hit;
    float timeOfImpact;
    std::vector<CollisionPoint> collisionPoints;
};

SweepResult sweepPointAndBounds(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepPointAndSphere(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepPointAndOBB(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const OrientedBox& obb,
    const glm::vec3& obbVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepSphereAndBounds(
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepOBBAndBounds(
    const OrientedBox& box,
    const glm::vec3& boxVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepBoundsAndBounds(
    const BoundingBox& boundsA,
    const glm::vec3& velocityA,
    const BoundingBox& boundsB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepSphereAndOBB(
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    const OrientedBox& obb,
    const glm::vec3& obbVelocity,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepSphereAndSphere(
    const BoundingSphere& sphereA,
    const glm::vec3& velocityA,
    const BoundingSphere& sphereB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance = 0.0f
);

SweepResult sweepOBBAndOBB(
    const OrientedBox& obbA,
    const glm::vec3& velocityA,
    const OrientedBox& obbB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance = 0.0f
);

#endif
