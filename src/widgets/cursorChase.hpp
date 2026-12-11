#pragma once

#include <algorithm>
#include <cmath>
#include "raylib.h"

enum class PetCommand {
    NONE,
    GO_TO_CURSOR
};

struct CursorChaseConfig {
    float maxSpeed = 240.0f;
    float arrivalRadius = 28.0f;
    float stopRadius = 8.0f;
    float smoothFactor = 10.0f;
};

class CursorChaseController {
public:
    void setCommand(PetCommand cmd) {
        command_ = cmd;
        if (command_ != PetCommand::GO_TO_CURSOR) {
            velocity_ = { 0.0f, 0.0f };
        }
    }

    PetCommand getCommand() const {
        return command_;
    }

    bool isActive() const {
        return command_ == PetCommand::GO_TO_CURSOR;
    }

    // Actualiza un punto (por ejemplo, el centro de la mascota en pantalla) hacia targetScreenPos
    Vector2 update(Vector2 currentPos, Vector2 targetScreenPos, float deltaTime, const CursorChaseConfig& cfg) {
        if (command_ != PetCommand::GO_TO_CURSOR || deltaTime <= 0.0f) {
            return currentPos;
        }

        float dx = targetScreenPos.x - currentPos.x;
        float dy = targetScreenPos.y - currentPos.y;
        float distance = std::hypot(dx, dy);

        if (distance <= cfg.stopRadius) {
            velocity_ = { 0.0f, 0.0f };
            command_ = PetCommand::NONE;
            return currentPos;
        }

        float dirX = dx / distance;
        float dirY = dy / distance;

        float speed = cfg.maxSpeed;
        if (distance < cfg.arrivalRadius) {
            speed = cfg.maxSpeed * (distance / cfg.arrivalRadius);
        }

        float desiredVx = dirX * speed;
        float desiredVy = dirY * speed;

        float alpha = 1.0f - std::exp(-cfg.smoothFactor * deltaTime);
        velocity_.x += (desiredVx - velocity_.x) * alpha;
        velocity_.y += (desiredVy - velocity_.y) * alpha;

        return {
            currentPos.x + velocity_.x * deltaTime,
            currentPos.y + velocity_.y * deltaTime
        };
    }

    Vector2 getVelocity() const {
        return velocity_;
    }

private:
    PetCommand command_ = PetCommand::NONE;
    Vector2 velocity_{ 0.0f, 0.0f };
};
