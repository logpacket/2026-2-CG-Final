#include "exhibition/exhibits/Exhibits.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"

#include <glm/gtc/quaternion.hpp>

#include <cstdio>
#include <stdexcept>
#include <utility>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;

// 모델 파일이 없거나 깨져도 전시는 계속한다 (CODING_CONVENTION 7: 계속할 수 있는 실패).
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

std::vector<ExhibitSpec> exhibitSpecs()
{
    // 색은 sRGB. 방향광이 하나뿐이라 금속도가 높으면 확산광이 줄어 어둡게 보이므로 metallic 을 낮게 둔다.
    // 부품 사이를 1.2 m 쯤 띄워 x 축을 따라 한 줄로 놓는다.
    // 항목 순서: 경로, {색, metallic, roughness}, 바닥 위 자리 (x, z), y축 회전
    return {
        {"models/gear.obj", {{0.78f, 0.60f, 0.28f}, 0.4f, 0.35f}, {-6.2f, 0.0f}, 0.0f},
        {"models/cranksharft.obj", {{0.55f, 0.56f, 0.60f}, 0.4f, 0.30f}, {-2.8f, 0.0f}, 0.0f},
        {"models/cylinder_block.obj", {{0.42f, 0.47f, 0.55f}, 0.2f, 0.55f}, {1.0f, 0.0f}, 0.0f},
        {"models/piston_assembly.obj", {{0.75f, 0.76f, 0.78f}, 0.3f, 0.40f}, {4.7f, 0.0f}, 0.0f},
        {"models/spark_plug.obj", {{0.92f, 0.91f, 0.88f}, 0.0f, 0.30f}, {6.9f, 0.0f}, 0.0f},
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
