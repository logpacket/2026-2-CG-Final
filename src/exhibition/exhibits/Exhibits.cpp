#include "exhibition/exhibits/Exhibits.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "core/math/Aabb.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/MaterialPresets.h"
#include "exhibition/room/ExhibitionRoom.h"

#include <glm/gtc/quaternion.hpp>

#include <cstddef>
#include <cstdio>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;

MeshData loadMeshOrBox(const std::string& objPath)
{
    try {
        return loadObj(assetPath(objPath));
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[Exhibits] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}

}  // namespace

// 부품은 부품 받침대 0 번부터 하나씩 올린다. 0 번은 +Z 쪽(처음 카메라 쪽)이고 위에서 볼 때 반시계 방향으로 이어진다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 kDarkGrayMetal 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    struct Part {
        const char* objPath;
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

Exhibits loadExhibits(const std::vector<ExhibitSpec>& specs, float floorHeightMeters)
{
    Exhibits exhibits;
    // 처음에 개수만큼 잡아 두어 meshes 가 재할당되지 않게 한다 (objects 가 그 원소를 가리킨다).
    exhibits.meshes.reserve(specs.size());
    exhibits.objects.reserve(specs.size());
    for (const ExhibitSpec& spec : specs) {
        const MeshData data = loadMeshOrBox(spec.objPath);
        Transform rotated;
        rotated.rotation = glm::angleAxis(spec.yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
        const Aabb localBounds = computeBounds(data);
        Transform transform = placedOnFloor(rotated, localBounds, spec.floorPositionXZ);
        transform.position.y += floorHeightMeters;
        exhibits.meshes.emplace_back(data);
        exhibits.objects.push_back({&exhibits.meshes.back(), localBounds, spec.material, transform});
    }
    return exhibits;
}

std::optional<ExhibitHit> pickExhibit(const std::vector<SceneObject>& exhibits, const Ray& ray)
{
    std::optional<ExhibitHit> nearest;
    for (std::size_t i = 0; i < exhibits.size(); ++i) {
        const Aabb worldBounds = exhibits[i].localBounds.transformed(exhibits[i].transform.matrix());
        const std::optional<float> distance = intersect(ray, worldBounds);
        if (distance.has_value() && (!nearest.has_value() || *distance < nearest->distance)) {
            nearest = ExhibitHit{i, *distance};
        }
    }
    return nearest;
}
