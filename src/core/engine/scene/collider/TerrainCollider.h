#ifndef TOOMANYBLOCKS_TERRAINCOLLIDER_H
#define TOOMANYBLOCKS_TERRAINCOLLIDER_H

#include "engine/scene/collider/Collider.h"

class TerrainCollider : public Collider {
public:
    virtual bool isBlockSolid(const glm::ivec3& worldBlockPosition) const = 0;

    inline ColliderType getColliderType() const override { return ColliderType::Terrain; }
};

#endif
