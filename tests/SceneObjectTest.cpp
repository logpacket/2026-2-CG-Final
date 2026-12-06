#include "engine/scene/SceneObject.h"

#include "core/geometry/Primitives.h"
#include "TestFramework.h"

namespace {

SceneObject placedAt(const Bvh& bvh, const glm::vec3& position)
{
    SceneObject object;
    object.bvh = &bvh;
    object.localBounds = bvh.bounds();
    object.transform.position = position;
    return object;
}

}  // namespace

TEST_CASE(sceneObjectsOverlapOnlyWhenSurfacesMeet)
{
    const Bvh box(makeBox(glm::vec3(1.0f)));
    const SceneObject origin = placedAt(box, glm::vec3(0.0f));
    CHECK(overlaps(origin, placedAt(box, glm::vec3(0.5f, 0.0f, 0.0f))));
    CHECK(overlaps(origin, placedAt(box, glm::vec3(1.0f, 0.0f, 0.0f))));
    CHECK(!overlaps(origin, placedAt(box, glm::vec3(1.01f, 0.0f, 0.0f))));
}

TEST_CASE(partAboveFloorPlateWithGapDoesNotOverlap)
{
    const Bvh plate(makeBox(glm::vec3(20.0f, 0.2f, 20.0f)));
    const Bvh part(makeBox(glm::vec3(1.0f)));
    const SceneObject floor = placedAt(plate, glm::vec3(0.0f, -0.1f, 0.0f));
    CHECK(!overlaps(placedAt(part, glm::vec3(3.0f, 0.51f, 3.0f)), floor));
    CHECK(overlaps(placedAt(part, glm::vec3(3.0f, 0.4f, 3.0f)), floor));
}

TEST_CASE(objectWithoutBvhNeverCollides)
{
    const Bvh box(makeBox(glm::vec3(1.0f)));
    SceneObject decoration = placedAt(box, glm::vec3(0.0f));
    decoration.bvh = nullptr;
    CHECK(!overlaps(decoration, placedAt(box, glm::vec3(0.0f))));
}
