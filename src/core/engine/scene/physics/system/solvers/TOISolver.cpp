#include "TOISolver.h"

#include "Logger.h"
#include "engine/scene/Scene.h"
#include "engine/scene/physics/collision/CollisionResolve.h"
#include "engine/scene/physics/collision/Sweep.h"

static constexpr float GROUND_NORMAL_THRESHOLD = 0.7f;

static bool isMovable(const PhysicsBody* body) {
    return body != nullptr && body->isPhysicsEnabled() && body->getPhysicsBodyType() != PhysicsBodyType::Static;
}

void TOISolver::buildLookupTree(const std::vector<Collider*>& colliders, float remainingTime) {
    m_colliderToTreeNode.clear();
    m_sweptColliderAabbTree.clear();

    for (Collider* collider : colliders) {
        if (collider == nullptr || !collider->isCollisionEnabled()) continue;

        const BoundingBox& currentBounds = collider->getGlobalBounds();

        if (currentBounds.isInvalid()) continue;

        PhysicsBody* body = collider->findParentByType<PhysicsBody>();

        glm::vec3 displacement(0.0f);
        if (body != nullptr && body->isPhysicsEnabled() && body->getPhysicsBodyType() != PhysicsBodyType::Static) {
            displacement = body->getVelocity() * remainingTime;
        }

        BoundingBox sweptBounds = BoundingBox::combined(currentBounds, currentBounds.movedBy(displacement));
        int node = m_sweptColliderAabbTree.insert(collider, sweptBounds);
        m_colliderToTreeNode.emplace(collider, ColliderInfo{body, node});
    }
}

void TOISolver::updateLookupTree(float remainingTime) {
    for (const auto& [collider, info] : m_colliderToTreeNode) {
        glm::vec3 displacement = getVelocityOf(collider) * remainingTime;

        const BoundingBox& currentBounds = collider->getGlobalBounds();

        BoundingBox sweptBounds = BoundingBox::combined(currentBounds, currentBounds.movedBy(displacement));

        m_sweptColliderAabbTree.update(info.treeNode, sweptBounds);
    }
}

glm::vec3 TOISolver::getVelocityOf(const Collider* collider) const {
    auto it = m_colliderToTreeNode.find(const_cast<Collider*>(collider));

    if (it == m_colliderToTreeNode.end() || !it->second.owner) return glm::vec3(0.0f);

    PhysicsBody* body = it->second.owner;

    if (!body->isPhysicsEnabled() || body->getPhysicsBodyType() == PhysicsBodyType::Static) return glm::vec3(0.0f);

    return body->getVelocity();
}

void TOISolver::updateGroundedStates(
    const std::vector<PhysicsBody*>& physicsBodies,
    const std::vector<ActiveCollision>& impactCollision
) {
    for (PhysicsBody* body : physicsBodies) {
        body->setGrounded(false);
    }

    for (const ActiveCollision& collision : impactCollision) {
        if (collision.bodyA && collision.point.normal.y >= GROUND_NORMAL_THRESHOLD) {
            collision.bodyA->setGrounded(true);
        };
        if (collision.bodyB && collision.point.normal.y <= -GROUND_NORMAL_THRESHOLD) {
            collision.bodyB->setGrounded(true);
        }
    }
}

void TOISolver::advanceBodies(const std::vector<PhysicsBody*>& bodies, float deltaTime) {
    for (PhysicsBody* body : bodies) {
        if (!body || !body->isPhysicsEnabled()) continue;

        if (body->getPhysicsBodyType() == PhysicsBodyType::Static) continue;

        glm::vec3 displacement = body->getVelocity() * deltaTime;

        Transform tr = body->getLocalTransform();
        tr.setPosition(tr.getPosition() + displacement);
        body->setLocalTransform(tr);
    }
}

TOIResult TOISolver::findEarliestCollision(const std::vector<Collider*>& colliders, float remainingTime) {
    TOIResult earliest{};
    earliest.hit = false;
    earliest.time = remainingTime;

    for (Collider* colliderA : colliders) {
        if (colliderA == nullptr || !colliderA->isCollisionEnabled()) continue;

        const BoundingBox& boundsA = colliderA->getGlobalBounds();

        if (boundsA.isInvalid()) continue;

        glm::vec3 velocityA = getVelocityOf(colliderA);

        BoundingBox sweptBoundsA = BoundingBox::combined(boundsA, boundsA.movedBy(velocityA * remainingTime));

        m_sweptColliderAabbTree.query(sweptBoundsA, [&](Collider* colliderB) {
            if (colliderB == nullptr || colliderB == colliderA || !colliderB->isCollisionEnabled()) return;
            if (std::less<Collider*>()(colliderB, colliderA)) return;

            // Overlap pairs are handled by sweepOverlaps and must not affect the impact timeline
            if (Collider::getCombinedCollisionResponse(*colliderA, *colliderB) != CollisionResponse::Block) return;

            m_broadphaseCandidatesBuffer.push_back(colliderB);
        });

        for (Collider* colliderB : m_broadphaseCandidatesBuffer) {
            auto itA = m_colliderToTreeNode.find(colliderA);
            auto itB = m_colliderToTreeNode.find(colliderB);

            if (itA == m_colliderToTreeNode.end() || itB == m_colliderToTreeNode.end()) continue;

            PhysicsBody* bodyA = itA->second.owner;
            PhysicsBody* bodyB = itB->second.owner;

            // Ignore colliders belonging to the same body
            if (bodyA != nullptr && bodyA == bodyB) continue;

            // Ignore static-static pairs
            if (!isMovable(bodyA) && !isMovable(bodyB)) continue;

            glm::vec3 velocityA = getVelocityOf(colliderA);
            glm::vec3 velocityB = getVelocityOf(colliderB);

            SweepResult result = m_collisionDetector->sweep(colliderA, velocityA, colliderB, velocityB, remainingTime);

            if (!result.hit) continue;

            float time = result.timeOfImpact;
            if (time < 0.0f || time > remainingTime) continue;

            // Ignore zero-time contacts that are not approaching
            std::vector<CollisionPoint> validPoints;

            for (const CollisionPoint& point : result.collisionPoints) {
                float relativeNormalVelocity = glm::dot(velocityA - velocityB, point.normal);

                // Ignore because not approaching
                if (time <= m_minImpactTimeThreshold && relativeNormalVelocity >= 0.0f) {
                    continue;
                }

                validPoints.push_back(point);
            }

            if (validPoints.empty()) continue;

            // Found an earlier impact: discard later contacts
            if (!earliest.hit || time < earliest.time - m_minImpactTimeThreshold) {
                earliest.hit = true;
                earliest.time = time;
                earliest.collisions.clear();
            }

            // Keep contacts occurring at approximately the same time
            if (std::fabs(time - earliest.time) <= m_minImpactTimeThreshold) {
                for (const CollisionPoint& point : validPoints) {
                    earliest.collisions.push_back({colliderA, colliderB, bodyA, bodyB, point});
                }
            }
        }
        m_broadphaseCandidatesBuffer.clear();
    }

    return earliest;
}

void TOISolver::sweepOverlaps(const std::vector<Collider*>& colliders, float stepTime) {
    if (stepTime <= 0.0f) return;

    for (Collider* colliderA : colliders) {
        if (colliderA == nullptr || !colliderA->isCollisionEnabled()) continue;

        auto itA = m_colliderToTreeNode.find(colliderA);

        if (itA == m_colliderToTreeNode.end()) continue;

        const BoundingBox& boundsA = colliderA->getGlobalBounds();

        if (boundsA.isInvalid()) continue;

        glm::vec3 velocityA = getVelocityOf(colliderA);

        BoundingBox sweptBoundsA = BoundingBox::combined(boundsA, boundsA.movedBy(velocityA * stepTime));

        m_sweptColliderAabbTree.query(sweptBoundsA, [&](Collider* colliderB) {
            if (colliderB == nullptr || colliderB == colliderA || !colliderB->isCollisionEnabled()) return;
            if (std::less<Collider*>()(colliderB, colliderA)) return;
            if (Collider::getCombinedCollisionResponse(*colliderA, *colliderB) != CollisionResponse::Overlap) return;

            // Already touched during an earlier step of this solve
            if (m_sweptOverlapsFromPreviousSolve.find({colliderA, colliderB}) != m_sweptOverlapsFromPreviousSolve.end())
                return;

            m_broadphaseCandidatesBuffer.push_back(colliderB);
        });

        for (Collider* colliderB : m_broadphaseCandidatesBuffer) {
            auto itB = m_colliderToTreeNode.find(colliderB);

            if (itB == m_colliderToTreeNode.end()) continue;

            PhysicsBody* bodyA = itA->second.owner;
            PhysicsBody* bodyB = itB->second.owner;

            // Ignore colliders belonging to the same body
            if (bodyA != nullptr && bodyA == bodyB) continue;

            // Ignore static-static pairs
            if (!isMovable(bodyA) && !isMovable(bodyB)) continue;

            glm::vec3 velocityB = getVelocityOf(colliderB);

            // An initial overlap is reported as a hit at time 0, so this covers
            // starting inside, entering and passing through within the step
            SweepResult result = m_collisionDetector->sweep(colliderA, velocityA, colliderB, velocityB, stepTime);

            if (!result.hit || result.timeOfImpact > stepTime) continue;

            m_sweptOverlapsFromPreviousSolve.insert({colliderA, colliderB});
        }
        m_broadphaseCandidatesBuffer.clear();
    }
}

void TOISolver::advanceAndSweepOverlaps(
    const std::vector<PhysicsBody*>& bodies,
    const std::vector<Collider*>& colliders,
    float stepTime
) {
    sweepOverlaps(colliders, stepTime);
    advanceBodies(bodies, stepTime);
}

TOISolver::TOISolver(CollisionDetector* detector)
    : m_collisionDetector(detector), m_maxSolveIterations(1), m_minImpactTimeThreshold(0.0f) {
    m_broadphaseCandidatesBuffer.reserve(1024);
}

void TOISolver::solve(
    const std::vector<PhysicsBody*>& physicsBodies,
    const std::vector<Collider*>& allColliders,
    Scene* scene,
    float deltaTime
) {
    m_sweptOverlapsFromPreviousSolve.clear();

    if (deltaTime <= 0.0f) return;

    float remainingTime = deltaTime;
    std::vector<ActiveCollision> impactCollisions;

    buildLookupTree(allColliders, remainingTime);

    for (unsigned int i = 0; i < m_maxSolveIterations && remainingTime > 0.0f; i++) {
        TOIResult result = findEarliestCollision(allColliders, remainingTime);

        if (!result.hit) {
            advanceAndSweepOverlaps(physicsBodies, allColliders, remainingTime);
            remainingTime = 0.0f;
            break;
        }

        float impactTime = std::clamp(result.time, 0.0f, remainingTime);

        if (impactTime > 0.0f) {
            advanceAndSweepOverlaps(physicsBodies, allColliders, impactTime);
            scene->updateSpatialDirtyComponents();
        }

        remainingTime -= impactTime;

        impactCollisions.insert(impactCollisions.end(), result.collisions.begin(), result.collisions.end());

        for (const ActiveCollision& collision : result.collisions) {
            resolveVelocitiesAlongNormal(collision.bodyA, collision.bodyB, collision.point.normal);
        }

        updateLookupTree(remainingTime);

        if (impactTime <= m_minImpactTimeThreshold && remainingTime > 0.0f) {
            float progressTime = std::min(remainingTime, m_minImpactTimeThreshold);

            advanceAndSweepOverlaps(physicsBodies, allColliders, progressTime);
            scene->updateSpatialDirtyComponents();

            remainingTime -= progressTime;
            updateLookupTree(remainingTime);
        }
    }

    if (remainingTime > 0.0f) {
        advanceAndSweepOverlaps(physicsBodies, allColliders, remainingTime);
    }

    updateGroundedStates(physicsBodies, impactCollisions);
}