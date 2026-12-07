#include "core/geometry/MeshFallback.h"

#include "TestFramework.h"

#include <stdexcept>

TEST_CASE(loadOrFallbackBoxKeepsLoadedMesh)
{
    const MeshData plane = makePlane(2.0f);
    const MeshData loaded = loadOrFallbackBox("Test", [] { return makePlane(2.0f); });
    CHECK(loaded.vertices.size() == plane.vertices.size());
    CHECK(loaded.indices.size() == plane.indices.size());
}

TEST_CASE(loadOrFallbackBoxUsesBoxWhenLoadingFails)
{
    const MeshData loaded =
        loadOrFallbackBox("Test", []() -> MeshData { throw std::runtime_error("missing model"); });
    const MeshData box = makeBox(glm::vec3(kFallbackBoxMeters));
    CHECK(loaded.vertices.size() == box.vertices.size());
    CHECK(loaded.indices.size() == box.indices.size());
}
