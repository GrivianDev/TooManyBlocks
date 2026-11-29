#ifndef TOOMANYBLOCKS_COLLISIONRESOLVE_H
#define TOOMANYBLOCKS_COLLISIONRESOLVE_H

#include <glm/vec3.hpp>

#include "engine/scene/physics/PhysicsBody.h"

void resolvePositionsAlongNormal(
    PhysicsBody* bodyA,
    PhysicsBody* bodyB,
    const glm::vec3& collisionNormal,
    float penetration,
    float correctionPercent
);

void resolveVelocitiesAlongNormal(PhysicsBody* bodyA, PhysicsBody* bodyB, const glm::vec3& collisionNormal);

#endif
