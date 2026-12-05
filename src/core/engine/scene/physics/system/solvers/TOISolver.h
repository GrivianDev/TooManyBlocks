#ifndef TOOMANYBLOCKS_TOISOLVER_H
#define TOOMANYBLOCKS_TOISOLVER_H

#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

#include "engine/scene/collider/Collider.h"
#include "engine/scene/physics/PhysicsBody.h"
#include "engine/scene/physics/collision/ActiveCollision.h"
#include "engine/scene/physics/collision/Collision.h"
#include "engine/scene/physics/collision/ColliderPair.h"
#include "engine/scene/physics/collision/CollisionDetector.h"
#include "engine/scene/spatial/AABBTree.h"

struct TOIResult {
    bool hit;
    float time;

    std::vector<ActiveCollision> collisions;
};

class Scene;

class TOISolver {
private:
    struct ColliderInfo {
        PhysicsBody* owner;
        int treeNode;
    };

    CollisionDetector* m_collisionDetector;

    unsigned int m_maxSolveIterations;
    float m_minImpactTimeThreshold;

    std::unordered_map<Collider*, ColliderInfo> m_colliderToTreeNode;
    AABBTree<Collider*> m_sweptColliderAabbTree;

    std::vector<Collider*> m_broadphaseCandidatesBuffer;

    ColliderPairSet m_sweptOverlapsFromPreviousSolve;

    void buildLookupTree(const std::vector<Collider*>& colliders, float remainingTime);

    void updateLookupTree(float remainingTime);

    glm::vec3 getVelocityOf(const Collider* collider) const;

    void updateGroundedStates(const std::vector<PhysicsBody*>& physicsBodies, const std::vector<ActiveCollision>& impactCollisions);

    void advanceBodies(const std::vector<PhysicsBody*>& bodies, float deltaTime);

    TOIResult findEarliestCollision(const std::vector<Collider*>& bodies, float remainingTime);

    void sweepOverlaps(const std::vector<Collider*>& colliders, float stepTime);

    void advanceAndSweepOverlaps(
        const std::vector<PhysicsBody*>& bodies,
        const std::vector<Collider*>& colliders,
        float stepTime
    );

public:
    TOISolver(CollisionDetector* detector);

    void solve(
        const std::vector<PhysicsBody*>& physicsBodies,
        const std::vector<Collider*>& allColliders,
        Scene* scene,
        float deltaTime
    );

    inline unsigned int getMaxSolveIterations() const { return m_maxSolveIterations; }

    inline void setMaxSolveIterations(unsigned int maxIterations) { m_maxSolveIterations = maxIterations; }

    inline float getMinImpactTimeThreshold() const { return m_minImpactTimeThreshold; }

    inline void setMinImpactTimeThreshold(float tolerance) { m_minImpactTimeThreshold = tolerance; }

    inline const ColliderPairSet& getSweptOverlaps() const { return m_sweptOverlapsFromPreviousSolve; }
};

#endif
