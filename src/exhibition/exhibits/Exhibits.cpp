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
    };
    const Part parts[] = {
        {"models/cylinder_block.obj", kDarkCeramicMetal},
        {"models/cylinderHead.obj", kDarkCeramicMetal},
        {"models/headCap.obj", kDarkCeramicMetal},
        {"models/camSharft.obj", kDarkGrayMetal},
        {"models/valve.obj", kDarkGrayMetal},
        {"models/spark_plug.obj", kDarkGrayMetal},
        {"models/IntakeManifold.obj", kPolishedSteel},
        {"models/ExhaustManifold.obj", kPolishedSteel},
        {"models/oilPan.obj", kBlackMetal},
        {"models/crankshaft.obj", kDarkGrayMetal},
        {"models/piston_assembly.obj", kGrayMetal},
    };
    static_assert(std::size(parts) <= kPartsStandCount, "every part needs its own parts stand");

    std::vector<ExhibitSpec> specs;
    specs.reserve(std::size(parts));
    for (std::size_t i = 0; i < std::size(parts); ++i) {
        specs.push_back(
            {parts[i].objPath, parts[i].material, partsStandPositionXZ(i), partsStandYawRadians(i)});
    }
    return specs;
}
