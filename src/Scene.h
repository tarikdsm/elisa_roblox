#pragma once

#include <vector>

#include "CondominioLayout.h"

struct CharacterState {
    Vec3 position{0.0f, 0.0f, 10.0f};
    Vec3 velocity{0.0f, 0.0f, 0.0f};
    float yawRadians = 0.0f;
    float pitchRadians = 0.0f;
    float walkCycleRadians = 0.0f;
    float moveBlend = 0.0f;
    float sprintBlend = 0.0f;
    bool isGrounded = true;
};

struct InputState {
    bool moveForward = false;
    bool moveBackward = false;
    bool moveLeft = false;
    bool moveRight = false;
    bool jumpPressed = false;
    bool sprintHeld = false;
    float lookDeltaX = 0.0f;
    float lookDeltaY = 0.0f;
};

class Scene {
public:
    Scene();

    void Update(float deltaSeconds, const InputState& input);

    [[nodiscard]] const WorldLayout& GetLayout() const;
    [[nodiscard]] const CharacterState& GetCharacter() const;

private:
    struct Obstacle {
        Vec3 center{};
        Vec3 halfExtents{};
    };

    void BuildObstacles();
    bool CollidesWithAnyObstacle(const Vec3& position) const;
    Vec3 ResolveMovementWithCollisions(const Vec3& currentPos, const Vec3& desiredPos) const;

    WorldLayout layout_;
    CharacterState character_;
    std::vector<Obstacle> obstacles_;
};
