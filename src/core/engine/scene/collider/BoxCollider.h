#ifndef TOOMANYBLOCKS_BOXCOLLIDER_H
#define TOOMANYBLOCKS_BOXCOLLIDER_H

#include "engine/geometry/Shapes.h"
#include "engine/scene/collider/Collider.h"

class BoxCollider : public Collider {
private:
    glm::vec3 m_center;
    glm::vec3 m_halfExtents;

public:
    BoxCollider(const glm::vec3& center, const glm::vec3& halfExtents = glm::vec3(0.5f));

    OrientedBox getLocalShape() const;

    OrientedBox getWorldShape() const;

    inline ColliderType getColliderType() const override { return ColliderType::OBB; }
};

#endif
