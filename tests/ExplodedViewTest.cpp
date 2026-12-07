#include "exhibition/exhibits/ExplodedView.h"

#include "TestFramework.h"

#include <vector>

namespace {

constexpr double kEpsilon = 1e-5;
constexpr float kExpectedSpreadMeters = 1.35f;  // 위 상자 바닥까지 0.5 + 틈 0.35 + 아래 상자 높이의 절반 0.5

SceneObject unitBoxAt(const glm::vec3& position)
{
    SceneObject object;
    object.localBounds.expand(glm::vec3(-0.5f));
    object.localBounds.expand(glm::vec3(0.5f));
    object.transform.position = position;
    return object;
}

void setBlockWithCrankBelow(Assembly& assembly, bool attached)
{
    AssemblySlot slot;
    slot.partId = "crank";
    slot.parentId = "block";
    slot.explodeDirection = glm::vec3(0.0f, -1.0f, 0.0f);
    assembly.setSlots({slot});
    if (attached) {
        CHECK(assembly.attach("crank", 0));
    }
}

std::vector<PartId> partIds()
{
    return {"block", "crank", "loose"};
}

std::vector<SceneObject> assembledObjects()
{
    return {unitBoxAt(glm::vec3(0.0f)), unitBoxAt(glm::vec3(0.0f)), unitBoxAt(glm::vec3(5.0f, 0.0f, 0.0f))};
}

}  // namespace

TEST_CASE(explodedViewAtZeroKeepsAssembledPositions)
{
    const std::vector<SceneObject> objects = assembledObjects();
    Assembly assembly;
    setBlockWithCrankBelow(assembly, true);
    const std::vector<Transform> shown = explodedTransforms(objects, partIds(), assembly, 0.0f);
    for (std::size_t i = 0; i < objects.size(); ++i) {
        CHECK_VEC3_NEAR(shown[i].position, objects[i].transform.position, kEpsilon);
    }
}

TEST_CASE(explodedViewSpreadsAttachedPartWithoutSinkingTheAssembly)
{
    const std::vector<SceneObject> objects = assembledObjects();
    Assembly assembly;
    setBlockWithCrankBelow(assembly, true);
    const std::vector<Transform> shown = explodedTransforms(objects, partIds(), assembly, 1.0f);

    CHECK_NEAR(shown[0].position.y - shown[1].position.y, kExpectedSpreadMeters, kEpsilon);
    CHECK_NEAR(shown[1].position.y, 0.0, kEpsilon);
    CHECK_VEC3_NEAR(shown[2].position, objects[2].transform.position, kEpsilon);
}

TEST_CASE(explodedViewMovesPartwayAtHalfAmount)
{
    Assembly assembly;
    setBlockWithCrankBelow(assembly, true);
    const std::vector<Transform> shown = explodedTransforms(assembledObjects(), partIds(), assembly, 0.5f);
    CHECK_NEAR(shown[0].position.y - shown[1].position.y, kExpectedSpreadMeters * 0.5f, kEpsilon);
}

TEST_CASE(explodedViewLeavesUnattachedPartsInPlace)
{
    const std::vector<SceneObject> objects = assembledObjects();
    Assembly assembly;
    setBlockWithCrankBelow(assembly, false);
    const std::vector<Transform> shown = explodedTransforms(objects, partIds(), assembly, 1.0f);
    for (std::size_t i = 0; i < objects.size(); ++i) {
        CHECK_VEC3_NEAR(shown[i].position, objects[i].transform.position, kEpsilon);
    }
}
