#ifndef TOOMANYBLOCKS_PHYSICSSYSTEM_H
#define TOOMANYBLOCKS_PHYSICSSYSTEM_H

#include <vector>

#include "engine/Updatable.h"
#include "engine/scene/collider/Collider.h"
#include "engine/scene/entities/Entity.h"
#include "engine/scene/physics/PhysicsBody.h"
#include "engine/scene/physics/collision/CollisionDetector.h"
#include "engine/scene/physics/collision/Linetrace.h"
#include "engine/scene/physics/system/solvers/ContactSolver.h"
#include "engine/scene/physics/system/solvers/OverlapSolver.h"
#include "engine/scene/physics/system/solvers/TOISolver.h"

class Scene;

class PhysicsSystem : public Updatable {
private:
    Scene* m_owningScene;
    CollisionDetector m_detector;
    ContactSolver m_contactSolver;
    TOISolver m_toiSolver;
    OverlapSolver m_overlapSolver;
    LineTracer m_lineTracer;

    glm::vec3 deriveAccelerationFor(const Entity* entity);

    void prepareBodies(const std::vector<PhysicsBody*>& bodies, float deltaTime);

public:
    PhysicsSystem(Scene* owningScene);

    ~PhysicsSystem() = default;

    void update(float deltaTime) override;

    inline void onColliderDestroyed(Collider* collider) { m_overlapSolver.onColliderDestroyed(collider); }

    TraceHit lineTraceSingle(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params = {}) const;

    std::vector<TraceHit> lineTraceMulti(
        const glm::vec3& start,
        const glm::vec3& delta,
        const TraceParams& params = {}
    ) const;

    bool lineTraceTest(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params = {}) const;
};

#endif
