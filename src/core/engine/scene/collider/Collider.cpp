#include "Collider.h"

CollisionResponse Collider::getCombinedCollisionResponse(const Collider& a, const Collider& b) {
    return combineResponses(
        a.getCollisionResponses().get(b.getCollisionChannel()), b.getCollisionResponses().get(a.getCollisionChannel())
    );
}

CollisionResponse Collider::combineResponses(CollisionResponse a, CollisionResponse b) {
    if (a == CollisionResponse::Ignore || b == CollisionResponse::Ignore) {
        return CollisionResponse::Ignore;
    }
    if (a == CollisionResponse::Overlap || b == CollisionResponse::Overlap) {
        return CollisionResponse::Overlap;
    }
    return CollisionResponse::Block;
}
