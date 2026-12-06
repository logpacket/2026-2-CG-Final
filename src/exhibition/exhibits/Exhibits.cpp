#include "exhibition/exhibits/Exhibits.h"

#include "exhibition/exhibits/MaterialPresets.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <cstddef>
#include <iterator>

// 부품은 부품 받침대 0 번부터 하나씩 올린다. 0 번은 +Z 쪽(처음 카메라 쪽)이고 위에서 볼 때 반시계 방향으로 이어진다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 kDarkGrayMetal 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    struct Part {
        const char* objPath = nullptr;
        Material material;
        float massKg = 0.0f;
    };
    const Part parts[] = {
        {"models/cylinder_block.obj", kDarkCeramicMetal, 30.0f},
        {"models/cylinderHead.obj", kDarkCeramicMetal, 12.0f},
        {"models/headCap.obj", kDarkCeramicMetal, 2.0f},
        {"models/camSharft.obj", kDarkGrayMetal, 3.0f},
        {"models/valve.obj", kDarkGrayMetal, 0.05f},
        {"models/spark_plug.obj", kDarkGrayMetal, 0.05f},
        {"models/IntakeManifold.obj", kPolishedSteel, 4.0f},
        {"models/ExhaustManifold.obj", kPolishedSteel, 6.0f},
        {"models/oilPan.obj", kBlackMetal, 3.0f},
        {"models/crankshaft.obj", kDarkGrayMetal, 15.0f},
        {"models/piston_assembly.obj", kGrayMetal, 0.9f},
    };
    static_assert(std::size(parts) <= kPartsStandCount, "every part needs its own parts stand");

    std::vector<ExhibitSpec> specs;
    specs.reserve(std::size(parts));
    for (std::size_t i = 0; i < std::size(parts); ++i) {
        specs.push_back({parts[i].objPath, parts[i].material, parts[i].massKg, partsStandPositionXZ(i),
                         partsStandYawRadians(i)});
    }
    return specs;
}
