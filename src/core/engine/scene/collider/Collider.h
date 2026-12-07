#ifndef TOOMANYBLOCKS_COLLIDER_H
#define TOOMANYBLOCKS_COLLIDER_H

#include <array>
#include <cstdint>
#include <stdexcept>

#include "engine/scene/SceneComponent.h"
#include "foundation/Observer.h"

constexpr size_t MAX_COLLISION_CHANNELS = 32;
constexpr uint8_t DEFAULT_COLLISION_CHANNELS = 0;

class Collider;

enum class ColliderType {
    AABB,
    Sphere,
    OBB,
    Terrain
};

enum class OverlapEventType {
    Begin,
    End
};

struct OverlapEvent {
    Collider* self;
    Collider* other;
    OverlapEventType type;
};

enum class CollisionResponse : uint8_t {
    Ignore,
    Overlap,
    Block
};

class CollisionResponses {
private:
    std::array<CollisionResponse, MAX_COLLISION_CHANNELS> m_responses;

public:
    inline CollisionResponses() { m_responses.fill(CollisionResponse::Block); }

    inline void set(uint8_t channel, CollisionResponse response) {
        if (channel >= MAX_COLLISION_CHANNELS) throw std::runtime_error("Invalid collision channel");
        m_responses[channel] = response;
    }

    inline void setAll(CollisionResponse response) { m_responses.fill(response); }

    inline CollisionResponse get(uint8_t channel) const {
        if (channel >= MAX_COLLISION_CHANNELS) throw std::runtime_error("Invalid collision channel");
        return m_responses[channel];
    }
};

class Collider : public SceneComponent, public Observable<const OverlapEvent&> {
protected:
    bool m_collisionEnabled;
    uint8_t m_collisionChannel;
    CollisionResponses m_collisionResponses;

public:
    // Combines both colliders responses into the effective response for their interaction.
    // The weakest response (Ignore > Overlap > Block) wins.
    static CollisionResponse getCombinedCollisionResponse(const Collider& a, const Collider& b);

    // Combines two individual responses with the same rule: the weakest response wins.
    static CollisionResponse combineResponses(CollisionResponse a, CollisionResponse b);

    inline Collider() : m_collisionEnabled(true), m_collisionChannel(DEFAULT_COLLISION_CHANNELS) {}

    inline void setCollisionEnabled(bool enabled) { m_collisionEnabled = enabled; }

    inline bool isCollisionEnabled() const { return m_collisionEnabled; }

    inline void setCollisionChannel(uint8_t channel) {
        if (channel >= MAX_COLLISION_CHANNELS) throw std::runtime_error("Invalid collision channel");
        m_collisionChannel = channel;
    }

    inline uint8_t getCollisionChannel() const { return m_collisionChannel; }

    inline CollisionResponses& getCollisionResponses() { return m_collisionResponses; }

    inline const CollisionResponses& getCollisionResponses() const { return m_collisionResponses; }

    inline virtual ColliderType getColliderType() const { return ColliderType::AABB; }
};

#endif
