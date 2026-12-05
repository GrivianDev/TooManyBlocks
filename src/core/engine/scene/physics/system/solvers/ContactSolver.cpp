#include "ContactSolver.h"

#include "engine/scene/Scene.h"
#include "engine/scene/physics/collision/CollisionResolve.h"

void ContactSolver::solvePositions(const std::vector<Collider*>& allColliders, Scene* scene) {
    float geometricTolerance = m_collisionDetector->getGeometricTolerance();
    float positionalCorrectionTarget = geometricTolerance * 0.5f;

    for (unsigned int i = 0; i < m_maxSolveIterations; i++) {
        bool correctedSomething = false;

        for (Collider* colliderA : allColliders) {
            if (colliderA == nullptr || !colliderA->isCollisionEnabled()) continue;

            BoundingBox queryBounds = colliderA->getGlobalBounds().extendedBy(geometricTolerance);

            scene->query(queryBounds, [&](Collider* colliderB) {
                if (colliderB == nullptr || colliderB == colliderA || !colliderB->isCollisionEnabled()) return;
                if (std::less<Collider*>()(colliderB, colliderA)) return;
                if (Collider::getCombinedCollisionResponse(*colliderA, *colliderB) != CollisionResponse::Block) return;

                m_broadphaseCandidatesBuffer.push_back(colliderB);
            });

            for (Collider* colliderB : m_broadphaseCandidatesBuffer) {
                PhysicsBody* bodyA = colliderA->findParentByType<PhysicsBody>();
                PhysicsBody* bodyB = colliderB->findParentByType<PhysicsBody>();

                if (bodyA != nullptr && bodyA == bodyB) continue;
                if (bodyA == nullptr && bodyB == nullptr) continue;

                CollisionResult result = m_collisionDetector->collide(colliderA, colliderB);

                if (!result.hit) continue;

                for (const CollisionPoint& collision : result.collisionPoints) {
                    m_activeCollisions.push_back({colliderA, colliderB, bodyA, bodyB, collision});

                    float correctionDistance = positionalCorrectionTarget + collision.penetration;
                    if (correctionDistance <= 0.00001f) {
                        continue;
                    }

                    resolvePositionsAlongNormal(bodyA, bodyB, collision.normal, correctionDistance, 1.0f);
                    correctedSomething = true;
                }
            }
            m_broadphaseCandidatesBuffer.clear();
        }

        if (!correctedSomething) break;

        scene->updateSpatialDirtyComponents();
    }
}

void ContactSolver::solveVelocities() {
    for (unsigned int i = 0; i < m_maxSolveIterations; i++) {
        for (const ActiveCollision& collision : m_activeCollisions) {
            resolveVelocitiesAlongNormal(collision.bodyA, collision.bodyB, collision.point.normal);
        }
    }
}

ContactSolver::ContactSolver(CollisionDetector* detector) : m_collisionDetector(detector), m_maxSolveIterations(1) {
    m_broadphaseCandidatesBuffer.reserve(1024);
}

void ContactSolver::solve(const std::vector<Collider*>& allColliders, Scene* scene) {
    solvePositions(allColliders, scene);
    solveVelocities();
    m_activeCollisions.clear();
}
