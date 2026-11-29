#ifndef TOOMANYBLOCKS_SPHERECOLLIDER_H
#define TOOMANYBLOCKS_SPHERECOLLIDER_H

#include "engine/geometry/BoundingVolume.h"
#include "engine/scene/collider/Collider.h"

class SphereCollider : public Collider {
private:
    BoundingSphere m_sphere;

public:
    SphereCollider(const glm::vec3& center, float radius = 0.5f);

    BoundingSphere getLocalShape() const;

    BoundingSphere getWorldShape() const;

    inline ColliderType getColliderType() const override { return ColliderType::Sphere; }
};

#endif
