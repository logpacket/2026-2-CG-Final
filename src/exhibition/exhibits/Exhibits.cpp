#include "exhibition/exhibits/Exhibits.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "exhibition/exhibits/MaterialPresets.h"

#include <glm/gtc/quaternion.hpp>

#include <cstdio>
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

// 첫째 줄(z = 0)은 처음부터 전시하던 부품, 둘째 줄(z = -7)은 나중에 모델링한 부품이다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 darkGrayMetalMaterial() 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    constexpr float kFrontRowZ = 0.0f;
    constexpr float kBackRowZ = -7.0f;
    return {
        {"models/gear.obj", darkGrayMetalMaterial(), {-6.2f, kFrontRowZ}, 0.0f},
        {"models/crankshaft.obj", darkGrayMetalMaterial(), {-2.8f, kFrontRowZ}, 0.0f},
        {"models/cylinder_block.obj", darkCeramicMetalMaterial(), {1.0f, kFrontRowZ}, 0.0f},
        {"models/piston_assembly.obj", grayMetalMaterial(), {4.7f, kFrontRowZ}, 0.0f},
        {"models/spark_plug.obj", darkGrayMetalMaterial(), {6.9f, kFrontRowZ}, 0.0f},

        {"models/camSharft.obj", darkGrayMetalMaterial(), {-7.0f, kBackRowZ}, 0.0f},
        {"models/cylinderHead.obj", darkCeramicMetalMaterial(), {-4.8f, kBackRowZ}, 0.0f},
        {"models/headCap.obj", darkCeramicMetalMaterial(), {-2.6f, kBackRowZ}, 0.0f},
        {"models/oilPan.obj", blackMetalMaterial(), {0.0f, kBackRowZ}, 0.0f},
        {"models/IntakeManifold.obj", polishedSteelMaterial(), {2.4f, kBackRowZ}, 0.0f},
        {"models/ExhaustManifold.obj", polishedSteelMaterial(), {4.8f, kBackRowZ}, 0.0f},
        {"models/valve.obj", darkGrayMetalMaterial(), {7.0f, kBackRowZ}, 0.0f},
    };
}

std::vector<Exhibit> loadExhibits(const std::vector<ExhibitSpec>& specs)
{
    std::vector<Exhibit> exhibits;
    exhibits.reserve(specs.size());
    for (const ExhibitSpec& spec : specs) {
        const MeshData data = loadMeshOrBox(spec.objPath);
        Transform rotated;
        rotated.rotation = glm::angleAxis(spec.yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
        const Aabb localBounds = computeBounds(data);
        const Transform transform = placedOnFloor(rotated, localBounds, spec.floorPositionXZ);
        exhibits.push_back({Mesh(data), localBounds, spec.material, transform});
    }
    return exhibits;
}

std::optional<ExhibitHit> pickExhibit(const std::vector<Exhibit>& exhibits, const Ray& ray)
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
