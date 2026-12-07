#include "exhibition/exhibits/Exhibits.h"

#include "exhibition/exhibits/MaterialPresets.h"
#include "exhibition/exhibits/PartIds.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <cstddef>
#include <iterator>
#include <map>
// 부품은 부품 받침대 0 번부터 하나씩 올린다. 0 번은 +Z 쪽(처음 카메라 쪽)이고 위에서 볼 때 반시계 방향으로 이어진다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 kDarkGrayMetal 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    struct Part {
        const char* objPath = nullptr;
        Material material;
        const char* id = nullptr;
        const char* displayName = nullptr;
    };
    const Part parts[] = {
        {"models/cylinder_block.obj", kDarkCeramicMetal, kCylinderBlockId, "Cylinder Block"},
        {"models/cylinderHead.obj", kDarkCeramicMetal, kCylinderHeadId, "Cylinder Head"},
        {"models/headCap.obj", kDarkCeramicMetal, kHeadCapId, "Cylinder Head Cap"},
        {"models/camShaft.obj", kDarkGrayMetal, kCamshaftId, "Camshaft (x2)"},
        {"models/valve.obj", kDarkGrayMetal, kValveId, "Valve + Valve Spring (x16)"},
        {"models/spark_plug.obj", kDarkGrayMetal, kSparkPlugId, "Spark Plug (x4)"},
        {"models/IntakeManifold.obj", kPolishedSteel, kIntakeManifoldId, "Intake Manifold"},
        {"models/ExhaustManifold.obj", kPolishedSteel, kExhaustManifoldId, "Exhaust Manifold"},
        {"models/oilPan.obj", kBlackMetal, kOilPanId, "Oil Pan"},
        {"models/crankshaft.obj", kDarkGrayMetal, kCrankshaftId, "Crankshaft + Flywheel + Timing Gear"},
        {"models/piston_assembly.obj", kGrayMetal, kPistonAssemblyId, "Piston + Connecting Rod (x4)"},
    };
    static_assert(std::size(parts) <= kPartsStandCount, "every part needs its own parts stand");
    std::vector<ExhibitSpec> specs;
    specs.reserve(std::size(parts));
    for (std::size_t i = 0; i < std::size(parts); ++i) {
        specs.push_back({parts[i].objPath, parts[i].material, partsStandPositionXZ(i),
                         partsStandYawRadians(i), parts[i].id, parts[i].displayName});
    }
    return specs;
}

std::string exhibitDisplayName(const std::string& partId)
{
    static const std::map<std::string, std::string> names = [] {
        std::map<std::string, std::string> byId;
        for (const ExhibitSpec& spec : exhibitSpecs()) {
            byId.emplace(spec.id, spec.displayName);
        }
        return byId;
    }();
    const auto name = names.find(partId);
    return name != names.end() ? name->second : partId;
}