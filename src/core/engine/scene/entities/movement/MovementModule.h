#ifndef TOOMANYBLOCKS_MOVEMENTMODULE_H
#define TOOMANYBLOCKS_MOVEMENTMODULE_H

#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>

enum class MovementMode {
    Walk,
    Fly,
    Swim,
    Spectator
};

class MovementModule {
private:
    MovementMode m_mmode;
    glm::vec3 m_inputDirection;
    float m_responsiveness;
    float m_movementSpeed;

public:
    MovementModule();

    inline MovementMode getMovementMode() const { return m_mmode; }
    inline const glm::vec3& getInputDirection() const { return m_inputDirection; }
    inline float getResponsiveness() const { return m_responsiveness; }
    inline float getMovementSpeed() const { return m_movementSpeed; }

    inline void setMovementMode(MovementMode mode) { m_mmode = mode; }
    inline void setInputDirection(const glm::vec3& direction) {
        float lengthSquared = glm::length2(direction);
        if (lengthSquared > 0.0f) {
            m_inputDirection = direction / std::sqrt(lengthSquared);
        } else {
            m_inputDirection = glm::vec3(0.0f);
        }
    }
    inline void setResponsiveness(float responsiveness) { m_responsiveness = responsiveness; }
    inline void setMovementSpeed(float speed) { m_movementSpeed = speed; }
};

#endif
