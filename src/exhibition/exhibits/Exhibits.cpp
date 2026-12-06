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
        const char* id = nullptr;
    };
    const Part parts[] = {
        {"models/cylinder_block.obj", kDarkCeramicMetal, "cylinder_block"},
        {"models/cylinderHead.obj", kDarkCeramicMetal, "cylinder_head"},
        {"models/headCap.obj", kDarkCeramicMetal, "head_cap"},
        {"models/camSharft.obj", kDarkGrayMetal, "camshaft"},
        {"models/valve.obj", kDarkGrayMetal, "valve"},
        {"models/spark_plug.obj", kDarkGrayMetal, "spark_plug"},
        {"models/IntakeManifold.obj", kPolishedSteel, "intake_manifold"},
        {"models/ExhaustManifold.obj", kPolishedSteel, "exhaust_manifold"},
        {"models/oilPan.obj", kBlackMetal, "oil_pan"},
        {"models/crankshaft.obj", kDarkGrayMetal, "crankshaft"},
        {"models/piston_assembly.obj", kGrayMetal, "piston_assembly"},
    };
    static_assert(std::size(parts) <= kPartsStandCount, "every part needs its own parts stand");
    std::vector<ExhibitSpec> specs;
    specs.reserve(std::size(parts));
    for (std::size_t i = 0; i < std::size(parts); ++i) {
        specs.push_back({parts[i].objPath, parts[i].material, partsStandPositionXZ(i),
                         partsStandYawRadians(i), parts[i].id});
    }
    return specs;
}