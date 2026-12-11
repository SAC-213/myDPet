#pragma once

#include <cmath>
#include "raylib.h"

enum class PetCommand {
  NONE,
  GO_TO_CURSOR
};

struct CursorChaseParams {
  float maxSpeed = 220.0f;
  float arrivalRadius = 24.0f;
  float stopRadius = 6.0f;
  float smoothFactor = 10.0f;
}

class CursorChaseController {
public:
  void setCommand(PetCommand cmd);
  PetCommand getCommand() const;
  bool isActive() const;

  Vector2 update(Vector2 currentPos, Vector2 targetScreenPos, float deltaTime, const CursorChangeParams& params);

private:
  PetCommand command_ = PetCommand::NONE;
  Vector2 velocity_{ 0.0f, 0.0f };
};
