#include "CondominioLayout.h"

std::size_t WorldLayout::houseCount() const {
    std::size_t total = 0;
    for (const WorldPoint& point : points) {
        if (point.type == PointType::House) {
            ++total;
        }
    }
    return total;
}

WorldLayout BuildDefaultCondominioLayout(const WorldConfig& config) {
    WorldLayout layout;

    // Portaria com dois portoes.
    layout.points.push_back({PointType::Gate, Vec3{-5.0f, 0.0f, 0.0f}});
    layout.points.push_back({PointType::Gate, Vec3{5.0f, 0.0f, 0.0f}});

    // Equipamentos iniciais do lado esquerdo.
    layout.points.push_back({PointType::LeisureArea, Vec3{-26.0f, 0.0f, config.leisureZ}});
    layout.points.push_back({PointType::Pool, Vec3{-26.0f, 0.0f, config.poolZ}});
    layout.points.push_back({PointType::TennisCourt, Vec3{-26.0f, 0.0f, config.tennisZ}});

    // 13 casas no lado esquerdo, iniciando apos a quadra.
    for (int i = 0; i < 13; ++i) {
        layout.points.push_back({PointType::House, Vec3{config.leftHouseX, 0.0f, config.leftStartZ + (i * config.leftHouseSpacing)}});
    }

    // 14 casas no lado direito.
    for (int i = 0; i < 14; ++i) {
        layout.points.push_back({PointType::House, Vec3{config.rightHouseX, 0.0f, config.rightStartZ + (i * config.rightHouseSpacing)}});
    }

    // Rotatoria no final da rua.
    layout.points.push_back({PointType::Roundabout, Vec3{0.0f, 0.0f, config.roadLength - 10.0f}});

    return layout;
}
