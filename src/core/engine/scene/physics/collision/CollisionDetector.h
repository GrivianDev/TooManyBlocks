#ifndef TOOMANYBLOCKS_COLLISIONDETECTOR_H
#define TOOMANYBLOCKS_COLLISIONDETECTOR_H

#include "engine/scene/collider/Collider.h"
#include "engine/scene/physics/collision/Collision.h"
#include "engine/scene/physics/collision/Sweep.h"

class TerrainCollider;

class CollisionDetector {
private:
    float m_geometricTolerance;

    CollisionResult collideRegular(const Collider* a, const Collider* b, ColliderType typeA, ColliderType typeB) const;

    CollisionResult collideTerrain(const Collider* a, const Collider* b) const;

    SweepResult sweepRegular(
        const Collider* a,
        const glm::vec3& velocityA,
        const Collider* b,
        const glm::vec3& velocityB,
        ColliderType typeA,
        ColliderType typeB,
        float maxTime
    ) const;

    SweepResult sweepTerrain(
        const Collider* a,
        const glm::vec3& velocityA,
        const Collider* b,
        const glm::vec3& velocityB,
        float maxTime
    ) const;

    SweepResult sweepPointTerrain(
        const glm::vec3& point,
        const glm::vec3& pointVelocity,
        const TerrainCollider* terrain,
        const glm::vec3& terrainVelocity,
        float maxTime,
        glm::ivec3* outBlock
    ) const;

public:
    CollisionDetector();

    CollisionResult collide(const Collider* a, const Collider* b) const;

    SweepResult sweep(
        const Collider* a,
        const glm::vec3& velocityA,
        const Collider* b,
        const glm::vec3& velocityB,
        float maxTime
    ) const;

    SweepResult sweepPoint(
        const glm::vec3& point,
        const glm::vec3& pointVelocity,
        const Collider* target,
        const glm::vec3& targetVelocity,
        float maxTime,
        glm::ivec3* outBlock = nullptr
    ) const;

    inline float getGeometricTolerance() const { return m_geometricTolerance; }

    inline void setGeometricTolerance(float tolerance) { m_geometricTolerance = tolerance; }
};

#endif
