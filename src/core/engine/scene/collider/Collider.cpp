#include "Collider.h"

CollisionResponse Collider::getCombinedCollisionResponse(const Collider& a, const Collider& b) {
    CollisionResponse responseA = a.getCollisionResponses().get(b.getCollisionChannel());
    CollisionResponse responseB = b.getCollisionResponses().get(a.getCollisionChannel());

    if (responseA == CollisionResponse::Ignore || responseB == CollisionResponse::Ignore) {
        return CollisionResponse::Ignore;
    }
    if (responseA == CollisionResponse::Overlap || responseB == CollisionResponse::Overlap) {
        return CollisionResponse::Overlap;
    }
    return CollisionResponse::Block;
}
