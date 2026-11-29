#ifndef TOOMANYBLOCKS_ENTITY_H
#define TOOMANYBLOCKS_ENTITY_H

#include <memory>

#include "engine/Updatable.h"
#include "engine/scene/Transform.h"
#include "engine/scene/entities/controllers/Controller.h"
#include "engine/scene/entities/movement/MovementModule.h"
#include "engine/scene/physics/PhysicsBody.h"

class MovementModule;

class Entity : public PhysicsBody, public Updatable {
    friend class Controller;

protected:
    std::unique_ptr<MovementModule> m_movementModule;
    Controller* m_controller;

public:
    Entity();
    virtual ~Entity();

    void update(float deltaTime) override;

    inline void enableMovement() {
        if (!m_movementModule) m_movementModule = std::make_unique<MovementModule>();
    }

    inline void disableMovement() { m_movementModule.reset(); }

    inline bool hasMovementModule() const { return m_movementModule != nullptr; }

    inline const MovementModule* getMovementModule() const { return m_movementModule.get(); }

    inline MovementModule* getMovementModule() { return m_movementModule.get(); }

    inline Controller* getController() const { return m_controller; }

    inline bool isPossessed() const { return m_controller != nullptr; }
};

#endif
