#ifndef TOOMANYBLOCKS_ACTIVECOLLISION_H
#define TOOMANYBLOCKS_ACTIVECOLLISION_H

#include "engine/scene/physics/collision/Collision.h"

class Collider;
class PhysicsBody;

struct ActiveCollision {
    Collider* colliderA;
    Collider* colliderB;

    PhysicsBody* bodyA;
    PhysicsBody* bodyB;

    CollisionPoint point;
};

#endif
