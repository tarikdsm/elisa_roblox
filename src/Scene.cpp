#include "Scene.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kCharacterRadius = 0.28f;
constexpr float kWorldMinX = -36.0f;
constexpr float kWorldMaxX = 36.0f;
constexpr float kWorldMinZ = -2.0f;
constexpr float kWorldMaxZ = 300.0f;
constexpr float kMouseSensitivity = 0.0022f;
constexpr float kMaxPitch = 1.15f;
constexpr float kJumpSpeed = 7.0f;
constexpr float kGravity = -18.0f;
}

Scene::Scene()
    : layout_(BuildDefaultCondominioLayout()) {
    BuildObstacles();
}

void Scene::BuildObstacles() {
    obstacles_.clear();
    obstacles_.reserve(layout_.points.size() + 2);

    for (const WorldPoint& point : layout_.points) {
        switch (point.type) {
        case PointType::House:
            // Casa com 500 m2 de area total em 2 andares: 250 m2 por piso (20 m x 12.5 m).
            obstacles_.push_back({point.position, Vec3{10.0f, 8.5f, 6.25f}});
            break;
        case PointType::Gate:
            obstacles_.push_back({Vec3{point.position.x, 2.0f, point.position.z}, Vec3{1.2f, 2.2f, 1.2f}});
            break;
        case PointType::Pool:
            obstacles_.push_back({point.position, Vec3{4.0f, 1.0f, 7.5f}});
            break;
        case PointType::LeisureArea:
            obstacles_.push_back({point.position, Vec3{6.0f, 1.0f, 6.0f}});
            break;
        case PointType::TennisCourt:
            obstacles_.push_back({point.position, Vec3{5.485f, 1.0f, 11.885f}});
            break;
        case PointType::Roundabout:
            // Rotatoria e area de passagem, sem bloqueio.
            break;
        }
    }
}

bool Scene::CollidesWithAnyObstacle(const Vec3& position) const {
    for (const Obstacle& obstacle : obstacles_) {
        const float minX = obstacle.center.x - obstacle.halfExtents.x - kCharacterRadius;
        const float maxX = obstacle.center.x + obstacle.halfExtents.x + kCharacterRadius;
        const float minZ = obstacle.center.z - obstacle.halfExtents.z - kCharacterRadius;
        const float maxZ = obstacle.center.z + obstacle.halfExtents.z + kCharacterRadius;

        if (position.x >= minX && position.x <= maxX && position.z >= minZ && position.z <= maxZ) {
            return true;
        }
    }

    return false;
}

Vec3 Scene::ResolveMovementWithCollisions(const Vec3& currentPos, const Vec3& desiredPos) const {
    Vec3 resolved = desiredPos;

    resolved.x = (std::clamp)(resolved.x, kWorldMinX, kWorldMaxX);
    resolved.z = (std::clamp)(resolved.z, kWorldMinZ, kWorldMaxZ);

    if (!CollidesWithAnyObstacle(resolved)) {
        return resolved;
    }

    Vec3 axisXAttempt = currentPos;
    axisXAttempt.x = resolved.x;
    if (!CollidesWithAnyObstacle(axisXAttempt)) {
        return axisXAttempt;
    }

    Vec3 axisZAttempt = currentPos;
    axisZAttempt.z = resolved.z;
    if (!CollidesWithAnyObstacle(axisZAttempt)) {
        return axisZAttempt;
    }

    return currentPos;
}

void Scene::Update(float deltaSeconds, const InputState& input) {
    constexpr float walkSpeed = 12.0f;
    constexpr float runSpeed = walkSpeed * 2.0f;
    constexpr float walkCycleSpeed = 9.0f;
    constexpr float runCycleMultiplier = 1.8f;
    constexpr float sprintJumpForwardBoost = 6.0f;

    character_.yawRadians += input.lookDeltaX * kMouseSensitivity;
    character_.pitchRadians -= input.lookDeltaY * kMouseSensitivity;
    character_.pitchRadians = (std::clamp)(character_.pitchRadians, -kMaxPitch, kMaxPitch);

    if (character_.yawRadians > 3.14159265f) {
        character_.yawRadians -= 6.28318531f;
    } else if (character_.yawRadians < -3.14159265f) {
        character_.yawRadians += 6.28318531f;
    }

    float forwardInput = 0.0f;
    float strafeInput = 0.0f;
    if (input.moveForward) {
        forwardInput += 1.0f;
    }
    if (input.moveBackward) {
        forwardInput -= 1.0f;
    }
    if (input.moveLeft) {
        strafeInput -= 1.0f;
    }
    if (input.moveRight) {
        strafeInput += 1.0f;
    }

    const bool runRequested = input.sprintHeld && (forwardInput > 0.0f);
    const float targetSpeed = runRequested ? runSpeed : walkSpeed;

    const float forwardX = std::sinf(character_.yawRadians);
    const float forwardZ = std::cosf(character_.yawRadians);
    const float rightX = std::cosf(character_.yawRadians);
    const float rightZ = -std::sinf(character_.yawRadians);

    Vec3 direction{};
    direction.x = (forwardX * forwardInput) + (rightX * strafeInput);
    direction.z = (forwardZ * forwardInput) + (rightZ * strafeInput);

    const float length = std::sqrt((direction.x * direction.x) + (direction.z * direction.z));
    if (length > 0.0f) {
        direction.x /= length;
        direction.z /= length;
    }

    character_.velocity.x = direction.x * targetSpeed;
    character_.velocity.z = direction.z * targetSpeed;

    const float horizontalSpeed = std::sqrt((character_.velocity.x * character_.velocity.x) + (character_.velocity.z * character_.velocity.z));
    character_.moveBlend = (std::clamp)(horizontalSpeed / runSpeed, 0.0f, 1.0f);
    character_.sprintBlend = (runRequested && character_.moveBlend > 0.05f) ? 1.0f : 0.0f;

    if (character_.moveBlend > 0.05f && character_.isGrounded) {
        const float cycleBoost = 1.0f + (character_.sprintBlend * (runCycleMultiplier - 1.0f));
        character_.walkCycleRadians += deltaSeconds * walkCycleSpeed * cycleBoost * (0.45f + (0.55f * character_.moveBlend));
        if (character_.walkCycleRadians > 6.28318531f) {
            character_.walkCycleRadians -= 6.28318531f;
        }
    }

    if (input.jumpPressed && character_.isGrounded) {
        character_.velocity.y = kJumpSpeed;
        if (character_.sprintBlend > 0.5f) {
            character_.velocity.x += forwardX * sprintJumpForwardBoost;
            character_.velocity.z += forwardZ * sprintJumpForwardBoost;
        }
        character_.isGrounded = false;
    }

    character_.velocity.y += kGravity * deltaSeconds;

    Vec3 desiredPos = character_.position;
    desiredPos.x += character_.velocity.x * deltaSeconds;
    desiredPos.z += character_.velocity.z * deltaSeconds;
    desiredPos.y += character_.velocity.y * deltaSeconds;

    character_.position = ResolveMovementWithCollisions(character_.position, desiredPos);

    if (character_.position.y <= 0.0f) {
        character_.position.y = 0.0f;
        character_.velocity.y = 0.0f;
        character_.isGrounded = true;
    }
}

const WorldLayout& Scene::GetLayout() const {
    return layout_;
}

const CharacterState& Scene::GetCharacter() const {
    return character_;
}
