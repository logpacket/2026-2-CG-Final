// 조립 후보 슬롯의 선택 조건을 검증한다.
#include "engine/interaction/Assembly.h"
#include "TestFramework.h"

#include <map>

namespace {

Aabb makeBounds(float halfSize)
{
    Aabb bounds;
    bounds.expand(glm::vec3(-halfSize));
    bounds.expand(glm::vec3(halfSize));
    return bounds;
}

AssemblySlot makeSlot(const glm::vec3& position)
{
    AssemblySlot slot;
    slot.partId = "piston_assembly";
    slot.parentId = "cylinder_block";
    slot.localTransform.position = position;
    return slot;
}

std::map<PartId, Aabb> makeBoundsMap()
{
    return {
        {"cylinder_block", makeBounds(3.0f)},
        {"piston_assembly", makeBounds(0.5f)},
    };
}

}  // namespace

TEST_CASE(assemblyFindsCandidateInsideParentBounds)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot(glm::vec3(0.0f)),
    });

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", Transform{}},
    };

    const auto bounds = makeBoundsMap();

    CHECK(assembly.findCandidateSlot("piston_assembly", glm::vec2(0.0f), transforms, bounds) == 0);
}

TEST_CASE(assemblyRejectsCandidateOutsideParentBounds)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot(glm::vec3(0.0f)),
    });

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", Transform{}},
    };

    const auto bounds = makeBoundsMap();

    CHECK(!assembly.findCandidateSlot("piston_assembly", glm::vec2(5.0f), transforms, bounds).has_value());
}

TEST_CASE(assemblySelectsNearestCandidate)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot(glm::vec3(-2.0f, 0.0f, 0.0f)),
        makeSlot(glm::vec3(2.0f, 0.0f, 0.0f)),
    });

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", Transform{}},
    };

    const auto bounds = makeBoundsMap();

    CHECK(assembly.findCandidateSlot("piston_assembly", glm::vec2(-1.5f, 0.0f), transforms, bounds) == 0);
    CHECK(assembly.findCandidateSlot("piston_assembly", glm::vec2(1.5f, 0.0f), transforms, bounds) == 1);
}

TEST_CASE(assemblyRejectsCandidateForAttachedPart)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot(glm::vec3(0.0f)),
    });

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", Transform{}},
    };

    const auto bounds = makeBoundsMap();

    CHECK(assembly.attach("piston_assembly", 0));
    CHECK(!assembly.findCandidateSlot("piston_assembly", glm::vec2(0.0f), transforms, bounds).has_value());
}

TEST_CASE(assemblyCandidateFollowsParentTranslation)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot(glm::vec3(0.0f)),
    });

    Transform parent;
    parent.position = glm::vec3(10.0f, 0.0f, 0.0f);

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", parent},
    };

    const auto bounds = makeBoundsMap();

    CHECK(assembly.findCandidateSlot("piston_assembly", glm::vec2(10.0f, 0.0f), transforms, bounds) == 0);
    CHECK(!assembly.findCandidateSlot("piston_assembly", glm::vec2(0.0f), transforms, bounds).has_value());
}