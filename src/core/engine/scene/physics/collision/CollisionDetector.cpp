#include "CollisionDetector.h"

#include <cfloat>
#include <stdexcept>

#include "engine/scene/collider/BoxCollider.h"
#include "engine/scene/collider/SphereCollider.h"
#include "engine/scene/collider/TerrainCollider.h"

CollisionResult reverseResult(CollisionResult result) {
    for (size_t i = 0; i < result.collisionPoints.size(); i++) {
        result.collisionPoints[i].normal = -result.collisionPoints[i].normal;
    }
    return result;
}

SweepResult reverseResult(SweepResult result) {
    for (size_t i = 0; i < result.collisionPoints.size(); i++) {
        result.collisionPoints[i].normal = -result.collisionPoints[i].normal;
    }
    return result;
}

CollisionResult CollisionDetector::collideRegular(
    const Collider* a,
    const Collider* b,
    ColliderType typeA,
    ColliderType typeB
) const {
    switch (typeA) {
        case ColliderType::AABB:
            switch (typeB) {
                case ColliderType::AABB:
                    return collideBoundsAndBounds(a->getGlobalBounds(), b->getGlobalBounds(), m_geometricTolerance);

                case ColliderType::Sphere:
                    return reverseResult(collideSphereAndBounds(
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        a->getGlobalBounds(),
                        m_geometricTolerance
                    ));

                case ColliderType::OBB:
                    return reverseResult(collideOBBAndBounds(
                        static_cast<const BoxCollider*>(b)->getWorldShape(), a->getGlobalBounds(), m_geometricTolerance
                    ));

                default: break;
            }
            break;

        case ColliderType::Sphere:
            switch (typeB) {
                case ColliderType::AABB:
                    return collideSphereAndBounds(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        b->getGlobalBounds(),
                        m_geometricTolerance
                    );

                case ColliderType::Sphere:
                    return collideSphereAndSphere(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        m_geometricTolerance
                    );

                case ColliderType::OBB:
                    return collideSphereAndOBB(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        static_cast<const BoxCollider*>(b)->getWorldShape(),
                        m_geometricTolerance
                    );

                default: break;
            }
            break;

        case ColliderType::OBB:
            switch (typeB) {
                case ColliderType::AABB:
                    return collideOBBAndBounds(
                        static_cast<const BoxCollider*>(a)->getWorldShape(), b->getGlobalBounds(), m_geometricTolerance
                    );

                case ColliderType::Sphere:
                    return reverseResult(collideSphereAndOBB(
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        static_cast<const BoxCollider*>(a)->getWorldShape(),
                        m_geometricTolerance
                    ));

                case ColliderType::OBB:
                    return collideOBBAndOBB(
                        static_cast<const BoxCollider*>(a)->getWorldShape(),
                        static_cast<const BoxCollider*>(b)->getWorldShape(),
                        m_geometricTolerance
                    );

                default: break;
            }
            break;

        default: break;
    }

    throw std::runtime_error("Unsupported collider combination in CollisionDetector::collide");
}

CollisionResult CollisionDetector::collideTerrain(const Collider* a, const Collider* b) const {
    const TerrainCollider* terrainA = dynamic_cast<const TerrainCollider*>(a);
    const TerrainCollider* terrainB = dynamic_cast<const TerrainCollider*>(b);

    if (terrainA == nullptr && terrainB == nullptr) {
        throw std::runtime_error("collideTerrain called without a TerrainCollider");
    }
    if (terrainA && terrainB) {
        throw std::runtime_error("Terrain vs Terrain collision is not supported");
    }

    bool terrainIsA = terrainA != nullptr;
    const TerrainCollider* terrain = terrainIsA ? terrainA : terrainB;
    const Collider* other = terrainIsA ? b : a;

    const BoundingBox& otherBounds = other->getGlobalBounds();

    BoundingBox queryBounds = otherBounds.extendedBy(m_geometricTolerance);
    glm::ivec3 minBlock(glm::floor(queryBounds.min));
    glm::ivec3 maxBlock(glm::floor(queryBounds.max));

    CollisionResult result{};
    for (int x = minBlock.x; x <= maxBlock.x; x++) {
        for (int y = minBlock.y; y <= maxBlock.y; y++) {
            for (int z = minBlock.z; z <= maxBlock.z; z++) {
                glm::ivec3 blockPosition(x, y, z);

                if (!terrain->isBlockSolid(blockPosition)) continue;

                // Construct the world-space AABB of this block.
                BoundingBox blockBounds{blockPosition, blockPosition + 1};

                CollisionResult blockResult;
                switch (other->getColliderType()) {
                    case ColliderType::AABB:
                        blockResult = collideBoundsAndBounds(otherBounds, blockBounds, m_geometricTolerance);
                        break;
                    case ColliderType::Sphere: {
                        const SphereCollider* sphere = static_cast<const SphereCollider*>(other);
                        blockResult = collideSphereAndBounds(
                            sphere->getWorldShape(), blockBounds, m_geometricTolerance
                        );
                        break;
                    }
                    case ColliderType::OBB: {
                        const BoxCollider* box = static_cast<const BoxCollider*>(other);
                        blockResult = collideOBBAndBounds(box->getWorldShape(), blockBounds, m_geometricTolerance);
                        break;
                    }
                    case ColliderType::Terrain:
                        throw std::runtime_error("Terrain vs Terrain collision is not supported");
                    default: throw std::runtime_error("Unhandled collider type in CollisionDetector::collideTerrain");
                }

                if (!blockResult.hit) continue;

                result.hit = true;

                // If terrain is A, the block is B and the other collider
                // is A. Otherwise, reverse the normal.
                if (terrainIsA) {
                    blockResult = reverseResult(blockResult);
                }

                result.collisionPoints.insert(
                    result.collisionPoints.end(), blockResult.collisionPoints.begin(), blockResult.collisionPoints.end()
                );
            }
        }
    }

    return result;
}

SweepResult CollisionDetector::sweepRegular(
    const Collider* a,
    const glm::vec3& velocityA,
    const Collider* b,
    const glm::vec3& velocityB,
    ColliderType typeA,
    ColliderType typeB,
    float maxTime
) const {
    switch (typeA) {
        case ColliderType::AABB:
            switch (typeB) {
                case ColliderType::AABB:
                    return sweepBoundsAndBounds(
                        a->getGlobalBounds(), velocityA, b->getGlobalBounds(), velocityB, maxTime, m_geometricTolerance
                    );

                case ColliderType::Sphere:
                    return reverseResult(sweepSphereAndBounds(
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        velocityB,
                        a->getGlobalBounds(),
                        velocityA,
                        maxTime,
                        m_geometricTolerance
                    ));

                case ColliderType::OBB:
                    return reverseResult(sweepOBBAndBounds(
                        static_cast<const BoxCollider*>(b)->getWorldShape(),
                        velocityB,
                        a->getGlobalBounds(),
                        velocityA,
                        maxTime,
                        m_geometricTolerance
                    ));

                default: break;
            }
            break;

        case ColliderType::Sphere:
            switch (typeB) {
                case ColliderType::AABB:
                    return sweepSphereAndBounds(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        velocityA,
                        b->getGlobalBounds(),
                        velocityB,
                        maxTime,
                        m_geometricTolerance
                    );

                case ColliderType::Sphere:
                    return sweepSphereAndSphere(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        velocityA,
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        velocityB,
                        maxTime,
                        m_geometricTolerance
                    );

                case ColliderType::OBB:
                    return sweepSphereAndOBB(
                        static_cast<const SphereCollider*>(a)->getWorldShape(),
                        velocityA,
                        static_cast<const BoxCollider*>(b)->getWorldShape(),
                        velocityB,
                        maxTime,
                        m_geometricTolerance
                    );

                default: break;
            }
            break;

        case ColliderType::OBB:
            switch (typeB) {
                case ColliderType::AABB:
                    return sweepOBBAndBounds(
                        static_cast<const BoxCollider*>(a)->getWorldShape(),
                        velocityA,
                        b->getGlobalBounds(),
                        velocityB,
                        maxTime,
                        m_geometricTolerance
                    );

                case ColliderType::Sphere:
                    return reverseResult(sweepSphereAndOBB(
                        static_cast<const SphereCollider*>(b)->getWorldShape(),
                        velocityB,
                        static_cast<const BoxCollider*>(a)->getWorldShape(),
                        velocityA,
                        maxTime,
                        m_geometricTolerance
                    ));

                case ColliderType::OBB:
                    return sweepOBBAndOBB(
                        static_cast<const BoxCollider*>(a)->getWorldShape(),
                        velocityA,
                        static_cast<const BoxCollider*>(b)->getWorldShape(),
                        velocityB,
                        maxTime,
                        m_geometricTolerance
                    );

                default: break;
            }
            break;

        default: break;
    }

    throw std::runtime_error("Unsupported collider combination in CollisionDetector::sweep");
}

SweepResult CollisionDetector::sweepTerrain(
    const Collider* a,
    const glm::vec3& velocityA,
    const Collider* b,
    const glm::vec3& velocityB,
    float maxTime
) const {
    const TerrainCollider* terrainA = dynamic_cast<const TerrainCollider*>(a);
    const TerrainCollider* terrainB = dynamic_cast<const TerrainCollider*>(b);

    if (terrainA == nullptr && terrainB == nullptr) {
        throw std::runtime_error("sweepTerrain called without a TerrainCollider");
    }
    if (terrainA && terrainB) {
        throw std::runtime_error("Terrain vs Terrain sweep is not supported");
    }

    bool terrainIsA = terrainA != nullptr;

    const TerrainCollider* terrain = terrainIsA ? terrainA : terrainB;

    const Collider* other = terrainIsA ? b : a;

    const glm::vec3& terrainVelocity = terrainIsA ? velocityA : velocityB;
    const glm::vec3& otherVelocity = terrainIsA ? velocityB : velocityA;
    glm::vec3 relativeVelocity = otherVelocity - terrainVelocity;

    const BoundingBox& otherBounds = other->getGlobalBounds();

    // Calculate the swept AABB in the terrain's relative frame.
    BoundingBox expandedBounds = otherBounds.extendedBy(m_geometricTolerance);

    glm::vec3 displacement = relativeVelocity * maxTime;
    BoundingBox sweptBounds = BoundingBox::combined(expandedBounds, expandedBounds.movedBy(displacement));

    glm::ivec3 minBlock = glm::ivec3(glm::floor(sweptBounds.min));
    glm::ivec3 maxBlock = glm::ivec3(glm::floor(sweptBounds.max));

    SweepResult result{};
    result.hit = false;
    result.timeOfImpact = maxTime;

    // A small time tolerance for combining simultaneous block contacts.
    const float toiMergeTolerance = 1e-5f;

    for (int x = minBlock.x; x <= maxBlock.x; x++) {
        for (int y = minBlock.y; y <= maxBlock.y; y++) {
            for (int z = minBlock.z; z <= maxBlock.z; z++) {
                const glm::ivec3 blockPosition(x, y, z);

                if (!terrain->isBlockSolid(blockPosition)) {
                    continue;
                }

                BoundingBox blockBounds{blockPosition, blockPosition + 1};

                SweepResult blockResult{};

                switch (other->getColliderType()) {
                    case ColliderType::AABB:
                        blockResult = sweepBoundsAndBounds(
                            otherBounds, otherVelocity, blockBounds, terrainVelocity, maxTime, m_geometricTolerance
                        );
                        break;

                    case ColliderType::Sphere: {
                        const SphereCollider* sphere = static_cast<const SphereCollider*>(other);

                        blockResult = sweepSphereAndBounds(
                            sphere->getWorldShape(),
                            otherVelocity,
                            blockBounds,
                            terrainVelocity,
                            maxTime,
                            m_geometricTolerance
                        );
                        break;
                    }

                    case ColliderType::OBB: {
                        const BoxCollider* box = static_cast<const BoxCollider*>(other);

                        blockResult = sweepOBBAndBounds(
                            box->getWorldShape(),
                            otherVelocity,
                            blockBounds,
                            terrainVelocity,
                            maxTime,
                            m_geometricTolerance
                        );
                        break;
                    }

                    case ColliderType::Terrain: throw std::runtime_error("Terrain vs Terrain sweep is not supported");

                    default: throw std::runtime_error("Unhandled collider type in CollisionDetector::sweepTerrain");
                }

                if (!blockResult.hit) {
                    continue;
                }

                // Restore the original collider ordering.
                // The block sweep always treats the other collider as A
                // and the terrain block as B.
                if (terrainIsA) {
                    blockResult = reverseResult(blockResult);
                }

                // Keep only contacts belonging to the earliest impact.
                if (!result.hit || blockResult.timeOfImpact < result.timeOfImpact - toiMergeTolerance) {
                    result = blockResult;
                } else if (std::abs(blockResult.timeOfImpact - result.timeOfImpact) <= toiMergeTolerance) {
                    result.collisionPoints.insert(
                        result.collisionPoints.end(),
                        blockResult.collisionPoints.begin(),
                        blockResult.collisionPoints.end()
                    );
                }
            }
        }
    }

    return result;
}

CollisionDetector::CollisionDetector() : m_geometricTolerance(0.0f) {}

CollisionResult CollisionDetector::collide(const Collider* a, const Collider* b) const {
    if (a == nullptr || b == nullptr) return {};

    ColliderType typeA = a->getColliderType();
    ColliderType typeB = b->getColliderType();

    if (typeA == ColliderType::Terrain || typeB == ColliderType::Terrain) {
        return collideTerrain(a, b);
    }

    return collideRegular(a, b, typeA, typeB);
}

SweepResult CollisionDetector::sweep(
    const Collider* a,
    const glm::vec3& velocityA,
    const Collider* b,
    const glm::vec3& velocityB,
    float maxTime
) const {
    if (a == nullptr || b == nullptr || maxTime < 0.0f) return {};

    const ColliderType typeA = a->getColliderType();
    const ColliderType typeB = b->getColliderType();

    if (typeA == ColliderType::Terrain || typeB == ColliderType::Terrain) {
        return sweepTerrain(a, velocityA, b, velocityB, maxTime);
    }

    return sweepRegular(a, velocityA, b, velocityB, typeA, typeB, maxTime);
}

SweepResult CollisionDetector::sweepPointTerrain(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const TerrainCollider* terrain,
    const glm::vec3& terrainVelocity,
    float maxTime,
    glm::ivec3* outBlock
) const {
    glm::vec3 relativeVelocity = pointVelocity - terrainVelocity;

    float entryTime = 0.0f;
    float exitTime = maxTime;
    BoundingBox terrainBounds = terrain->getGlobalBounds().extendedBy(m_geometricTolerance);
    if (!terrainBounds.clipSegment(point, relativeVelocity, entryTime, exitTime)) return {};

    // Grid traversal (Amanatides & Woo): cells are visited in the order the point enters them
    glm::ivec3 cell = glm::ivec3(glm::floor(point + relativeVelocity * entryTime));
    glm::ivec3 step(0);
    glm::vec3 nextBoundaryTime(FLT_MAX);
    glm::vec3 timePerCell(FLT_MAX);

    for (int axis = 0; axis < 3; axis++) {
        float velocity = relativeVelocity[axis];
        if (std::abs(velocity) < 1e-12f) continue;

        step[axis] = velocity > 0.0f ? 1 : -1;
        float nextBoundary = static_cast<float>(velocity > 0.0f ? cell[axis] + 1 : cell[axis]);
        nextBoundaryTime[axis] = (nextBoundary - point[axis]) / velocity;
        timePerCell[axis] = 1.0f / std::abs(velocity);
    }

    glm::vec3 travel = glm::abs(relativeVelocity) * (exitTime - entryTime);
    int maxCellsCrossed = static_cast<int>(travel.x + travel.y + travel.z) + 4;

    for (int i = 0; i < maxCellsCrossed; i++) {
        if (terrain->isBlockSolid(cell)) {
            BoundingBox blockBounds{glm::vec3(cell), glm::vec3(cell) + 1.0f};

            SweepResult blockResult = sweepPointAndBounds(
                point, pointVelocity, blockBounds, terrainVelocity, maxTime, m_geometricTolerance
            );

            if (blockResult.hit) {
                if (outBlock) *outBlock = cell;
                return blockResult;
            }
        }

        int axis = 0;
        if (nextBoundaryTime[1] < nextBoundaryTime[axis]) axis = 1;
        if (nextBoundaryTime[2] < nextBoundaryTime[axis]) axis = 2;

        if (nextBoundaryTime[axis] > exitTime) break;

        cell[axis] += step[axis];
        nextBoundaryTime[axis] += timePerCell[axis];
    }

    return {};
}

SweepResult CollisionDetector::sweepPoint(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const Collider* target,
    const glm::vec3& targetVelocity,
    float maxTime,
    glm::ivec3* outBlock
) const {
    if (target == nullptr || maxTime < 0.0f) return {};

    switch (target->getColliderType()) {
        case ColliderType::AABB:
            return sweepPointAndBounds(
                point, pointVelocity, target->getGlobalBounds(), targetVelocity, maxTime, m_geometricTolerance
            );

        case ColliderType::Sphere:
            return sweepPointAndSphere(
                point,
                pointVelocity,
                static_cast<const SphereCollider*>(target)->getWorldShape(),
                targetVelocity,
                maxTime,
                m_geometricTolerance
            );

        case ColliderType::OBB:
            return sweepPointAndOBB(
                point,
                pointVelocity,
                static_cast<const BoxCollider*>(target)->getWorldShape(),
                targetVelocity,
                maxTime,
                m_geometricTolerance
            );

        case ColliderType::Terrain:
            return sweepPointTerrain(
                point, pointVelocity, static_cast<const TerrainCollider*>(target), targetVelocity, maxTime, outBlock
            );
    }

    throw std::runtime_error("Unhandled collider type in CollisionDetector::sweepPoint");
}
