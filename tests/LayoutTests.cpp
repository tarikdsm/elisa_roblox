#include <cassert>
#include <iostream>

#include "../src/CondominioLayout.h"

int main() {
    const WorldLayout layout = BuildDefaultCondominioLayout();

    assert(layout.houseCount() == 27 && "Quantidade de casas deve ser 27.");

    std::size_t gateCount = 0;
    std::size_t roundaboutCount = 0;
    std::size_t leftHouseCount = 0;
    std::size_t rightHouseCount = 0;

    for (const WorldPoint& p : layout.points) {
        if (p.type == PointType::Gate) {
            ++gateCount;
        }
        if (p.type == PointType::Roundabout) {
            ++roundaboutCount;
        }
        if (p.type == PointType::House && p.position.x < 0.0f) {
            ++leftHouseCount;
        }
        if (p.type == PointType::House && p.position.x > 0.0f) {
            ++rightHouseCount;
        }
    }

    assert(gateCount == 2 && "Devem existir dois portoes.");
    assert(roundaboutCount == 1 && "Deve existir uma rotatoria.");
    assert(leftHouseCount == 13 && "Lado esquerdo deve ter 13 casas.");
    assert(rightHouseCount == 14 && "Lado direito deve ter 14 casas.");

    std::cout << "Layout validado com sucesso." << std::endl;
    return 0;
}
