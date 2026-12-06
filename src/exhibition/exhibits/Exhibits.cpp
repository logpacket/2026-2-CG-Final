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

// 첫째 줄(z = 0)은 처음부터 전시하던 부품, 둘째 줄(z = -7)은 나중에모델링한 부품이다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 kDarkGrayMetal 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    constexpr float kFrontRowZ = 0.0f;
    constexpr float kBackRowZ = -7.0f;
    return {
        {"models/gear.obj", kDarkGrayMetal, {-6.2f, kFrontRowZ}, 0.0f, "gear"},
        {"models/crankshaft.obj", kDarkGrayMetal, {-2.8f, kFrontRowZ}, 0.0f, "crankshaft"},
        {"models/cylinder_block.obj", kDarkCeramicMetal, {1.0f, kFrontRowZ}, 0.0f, "cylinder_block"},
        {"models/piston_assembly.obj", kGrayMetal, {4.7f, kFrontRowZ}, 0.0f, "piston_assembly"},
        {"models/spark_plug.obj", kDarkGrayMetal, {6.9f, kFrontRowZ}, 0.0f, "spark_plug"},

        {"models/camSharft.obj", kDarkGrayMetal, {-7.0f, kBackRowZ}, 0.0f, "camshaft"},
        {"models/cylinderHead.obj", kDarkCeramicMetal, {-4.8f, kBackRowZ}, 0.0f, "cylinder_head"},
        {"models/headCap.obj", kDarkCeramicMetal, {-2.6f, kBackRowZ}, 0.0f, "head_cap"},
        {"models/oilPan.obj", kBlackMetal, {0.0f, kBackRowZ}, 0.0f, "oil_pan"},
        {"models/IntakeManifold.obj", kPolishedSteel, {2.4f, kBackRowZ}, 0.0f, "intake_manifold"},
        {"models/ExhaustManifold.obj", kPolishedSteel, {4.8f, kBackRowZ}, 0.0f, "exhaust_manifold"},
        {"models/valve.obj", kDarkGrayMetal, {7.0f, kBackRowZ}, 0.0f, "valve"},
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
        exhibits.push_back({Mesh(data), localBounds, spec.material, transform, spec.id});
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