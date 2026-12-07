#ifndef TOOMANYBLOCKS_LINETRACE_H
#define TOOMANYBLOCKS_LINETRACE_H

#include <functional>
#include <glm/glm.hpp>
#include <vector>

#include "engine/scene/collider/Collider.h"
#include "engine/scene/physics/collision/CollisionDetector.h"
#include "engine/scene/spatial/SpatialQueriable.h"

// A trace acts like a shapeless collider on `channel` that responds to other channels with `responses`.
// Blocking colliders stop the trace, overlapping ones are only reported by multi traces.
struct TraceParams {
    uint8_t channel = DEFAULT_COLLISION_CHANNELS;
    CollisionResponses responses;
    std::vector<const SceneComponent*> ignored;  // Also ignores every collider attached below these

    static TraceParams only(uint8_t objectChannel) {
        TraceParams params;
        params.responses.setAll(CollisionResponse::Ignore);
        params.responses.set(objectChannel, CollisionResponse::Block);
        return params;
    }

    TraceParams& ignore(const SceneComponent* component) {
        ignored.push_back(component);
        return *this;
    }
};

struct TraceHit {
    bool hit;
    Collider* collider;
    glm::vec3 position;
    glm::vec3 normal;  // Faces back towards the trace start
    float distance;
    glm::ivec3 block;  // Only set for terrain hits
};

class LineTracer {
private:
    enum class HitAction {
        Continue,  // Keep tracing the full remaining segment
        Clip,      // Ignore everything behind this hit
        Abort
    };

    const SpatialQueriable<Collider*>* m_broadphase;
    CollisionDetector m_detector;

    using HitCallback = std::function<HitAction(const TraceHit& hit, CollisionResponse response)>;

    void forEachHit(
        const glm::vec3& start,
        const glm::vec3& delta,
        const TraceParams& params,
        const HitCallback& onHit
    ) const;

public:
    explicit LineTracer(const SpatialQueriable<Collider*>* broadphase);

    // All traces go from start to start + delta

    // Closest blocking hit
    TraceHit single(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params = {}) const;

    // Overlapping hits sorted by distance, followed by the closest blocking hit if there is one
    std::vector<TraceHit> multi(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params = {}) const;

    // Whether anything blocks the segment, stops at the first blocking hit found
    bool test(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params = {}) const;
};

#endif
