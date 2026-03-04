#pragma once

#include <cstddef>
#include <vector>

#include "MathTypes.h"

enum class PointType {
    Gate,
    LeisureArea,
    Pool,
    TennisCourt,
    House,
    Roundabout
};

struct WorldPoint {
    PointType type = PointType::House;
    Vec3 position{};
};

struct WorldLayout {
    std::vector<WorldPoint> points;

    [[nodiscard]] std::size_t houseCount() const;
};

struct WorldConfig {
    float roadLength = 300.0f;
    float rightHouseX = 24.0f;
    float leftHouseX = -24.0f;
    float rightStartZ = 24.0f;
    float rightHouseSpacing = 20.0f;
    float leftStartZ = 88.0f;
    float leftHouseSpacing = 16.5f;
    float leisureZ = 18.0f;
    float poolZ = 42.0f;
    float tennisZ = 66.0f;
};

[[nodiscard]] WorldLayout BuildDefaultCondominioLayout(const WorldConfig& config = {});
