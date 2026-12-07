#include "Linetrace.h"

#include <algorithm>

#include "engine/scene/SceneComponent.h"

static bool isIgnored(const Collider* collider, const TraceParams& params) {
    for (const SceneComponent* current = collider; current != nullptr; current = current->getParent()) {
        if (std::find(params.ignored.begin(), params.ignored.end(), current) != params.ignored.end()) return true;
    }
    return false;
}

static CollisionResponse responseBetween(const Collider* collider, const TraceParams& params) {
    if (!collider->isCollisionEnabled() || isIgnored(collider, params)) return CollisionResponse::Ignore;

    return Collider::combineResponses(
        params.responses.get(collider->getCollisionChannel()), collider->getCollisionResponses().get(params.channel)
    );
}

void LineTracer::forEachHit(
    const glm::vec3& start,
    const glm::vec3& delta,
    const TraceParams& params,
    const HitCallback& onHit
) const {
    float length = glm::length(delta);

    m_broadphase->querySegment(start, delta, [&](Collider* collider, float maxFraction) {
        CollisionResponse response = responseBetween(collider, params);
        if (response == CollisionResponse::Ignore) return maxFraction;

        // With delta as velocity, the time of impact is the hits fraction of the segment
        TraceHit hit{};
        SweepResult sweep = m_detector.sweepPoint(start, delta, collider, glm::vec3(0.0f), maxFraction, &hit.block);
        if (!sweep.hit || sweep.collisionPoints.empty()) return maxFraction;

        hit.hit = true;
        hit.collider = collider;
        hit.position = sweep.collisionPoints.front().position;
        hit.normal = sweep.collisionPoints.front().normal;
        hit.distance = sweep.timeOfImpact * length;

        switch (onHit(hit, response)) {
            case HitAction::Clip: return sweep.timeOfImpact;
            case HitAction::Abort: return -1.0f;
            default: return maxFraction;
        }
    });
}

LineTracer::LineTracer(const SpatialQueriable<Collider*>* broadphase) : m_broadphase(broadphase) {}

TraceHit LineTracer::single(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params) const {
    TraceHit closest{};

    forEachHit(start, delta, params, [&](const TraceHit& hit, CollisionResponse response) {
        if (response != CollisionResponse::Block) return HitAction::Continue;

        closest = hit;
        return HitAction::Clip;
    });

    return closest;
}

std::vector<TraceHit> LineTracer::multi(
    const glm::vec3& start,
    const glm::vec3& delta,
    const TraceParams& params
) const {
    std::vector<TraceHit> hits;
    TraceHit closestBlock{};

    forEachHit(start, delta, params, [&](const TraceHit& hit, CollisionResponse response) {
        if (response == CollisionResponse::Overlap) {
            hits.push_back(hit);
            return HitAction::Continue;
        }

        closestBlock = hit;
        return HitAction::Clip;
    });

    if (closestBlock.hit) {
        hits.erase(
            std::remove_if(
                hits.begin(),
                hits.end(),
                [&closestBlock](const TraceHit& hit) { return hit.distance > closestBlock.distance; }
            ),
            hits.end()
        );
    }

    std::sort(hits.begin(), hits.end(), [](const TraceHit& a, const TraceHit& b) { return a.distance < b.distance; });

    if (closestBlock.hit) hits.push_back(closestBlock);

    return hits;
}

bool LineTracer::test(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params) const {
    bool blocked = false;

    forEachHit(start, delta, params, [&blocked](const TraceHit&, CollisionResponse response) {
        if (response != CollisionResponse::Block) return HitAction::Continue;

        blocked = true;
        return HitAction::Abort;
    });

    return blocked;
}
