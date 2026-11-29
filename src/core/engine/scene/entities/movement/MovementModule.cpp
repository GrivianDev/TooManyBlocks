#include "MovementModule.h"

MovementModule::MovementModule()
    : m_mmode(MovementMode::Walk),
      m_inputDirection(0.0f, 0.0f, -1.0f),
      m_responsiveness(10.0f),
      m_movementSpeed(0.0f) {}
