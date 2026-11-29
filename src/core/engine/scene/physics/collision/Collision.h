#ifndef TOOMANYBLOCKS_COLLISION_H
#define TOOMANYBLOCKS_COLLISION_H

#include <glm/vec3.hpp>
#include <vector>

#include "engine/geometry/BoundingVolume.h"
#include "engine/geometry/Shapes.h"

// Conventions
// - normal points from B towards A on collision
// - penetration is non-negative
// - position is a representative contact point
// - hit == false means no collision within the supplied tolerance
// - A tolerance-based contact has zero penetration

struct CollisionPoint {
    glm::vec3 position;
    glm::vec3 normal;
    float penetration;
};

struct CollisionResult {
    bool hit;
    std::vector<CollisionPoint> collisionPoints;
};

CollisionResult collidePointAndBounds(
    const glm::vec3& point,
    const BoundingBox& bounds,
    float geometricTolerance = 0.0f
);

CollisionResult collideSphereAndBounds(
    const BoundingSphere& sphere,
    const BoundingBox& bounds,
    float geometricTolerance = 0.0f
);

CollisionResult collideOBBAndBounds(const OrientedBox& obb, const BoundingBox& bounds, float geometricTolerance = 0.0f);

CollisionResult collideSphereAndOBB(
    const BoundingSphere& sphere,
    const OrientedBox& obb,
    float geometricTolerance = 0.0f
);

CollisionResult collideSphereAndSphere(
    const BoundingSphere& sphereA,
    const BoundingSphere& sphereB,
    float geometricTolerance = 0.0f
);

CollisionResult collideOBBAndOBB(
    const OrientedBox& obbA,
    const OrientedBox& obbB,
    float geometricTolerance = 0.0f
);

CollisionResult collideBoundsAndBounds(
    const BoundingBox& boundsA,
    const BoundingBox& boundsB,
    float geometricTolerance = 0.0f
);

#endif
