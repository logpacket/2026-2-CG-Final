// 부품의 조립 관계와 계층적 변환을 검증한다.
#include "engine/interaction/Assembly.h"

#include "TestFramework.h"

#include <algorithm>
#include <map>
#include <vector>

namespace {

constexpr double kEpsilon = 1e-5;

AssemblySlot makeSlot(const PartId& partId, const PartId& parentId, const glm::vec3& position)
{
    AssemblySlot slot;
    slot.partId = partId;
    slot.parentId = parentId;
    slot.localTransform.position = position;
    return slot;
}

}  // namespace

TEST_CASE(assemblyAttachesPartToSlot)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
    });

    CHECK(!assembly.isAttached("crankshaft"));
    CHECK(!assembly.isSlotOccupied(0));

    CHECK(assembly.attach("crankshaft", 0));

    CHECK(assembly.isAttached("crankshaft"));
    CHECK(assembly.isSlotOccupied(0));
    CHECK(assembly.attachedSlot("crankshaft") == 0);
}

TEST_CASE(assemblyRejectsInvalidAttachment)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
    });

    CHECK(!assembly.attach("crankshaft", 1));
    CHECK(!assembly.attach("spark_plug", 0));

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(!assembly.attach("crankshaft", 0));
}

TEST_CASE(assemblyDetachesPart)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
    });

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(assembly.detach("crankshaft"));

    CHECK(!assembly.isAttached("crankshaft"));
    CHECK(!assembly.isSlotOccupied(0));
    CHECK(!assembly.attachedSlot("crankshaft").has_value());
    CHECK(!assembly.detach("crankshaft"));

    CHECK(assembly.attach("crankshaft", 0));
}

TEST_CASE(assemblyRejectsCircularAttachment)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
        makeSlot("cylinder_block", "crankshaft", glm::vec3(0.0f)),
    });

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(!assembly.attach("cylinder_block", 1));
}

TEST_CASE(assemblyFindsRootAndMembers)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
        makeSlot("piston_assembly", "crankshaft", glm::vec3(0.0f)),
    });

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(assembly.attach("piston_assembly", 1));

    CHECK(assembly.rootOf("piston_assembly") == "cylinder_block");

    const auto members = assembly.membersOf("piston_assembly");

    CHECK(members.size() == 3);
    CHECK(std::find(members.begin(), members.end(), "cylinder_block") != members.end());
    CHECK(std::find(members.begin(), members.end(), "crankshaft") != members.end());
    CHECK(std::find(members.begin(), members.end(), "piston_assembly") != members.end());
}

TEST_CASE(assemblyComputesHierarchicalWorldTransform)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(1.0f, 0.0f, 0.0f)),
        makeSlot("piston_assembly", "crankshaft", glm::vec3(0.0f, 2.0f, 0.0f)),
    });

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(assembly.attach("piston_assembly", 1));

    Transform root;
    root.position = glm::vec3(3.0f, 0.0f, 0.0f);

    const std::map<PartId, Transform> transforms{
        {"cylinder_block", root},
    };

    const auto result = assembly.worldTransform("piston_assembly", transforms);

    CHECK(result.has_value());

    if (result.has_value()) {
        CHECK_VEC3_NEAR(result->position, glm::vec3(4.0f, 2.0f, 0.0f), kEpsilon);
    }
}

TEST_CASE(assemblyReturnsNoTransformForUnknownPart)
{
    const Assembly assembly;
    const std::map<PartId, Transform> transforms;

    CHECK(!assembly.worldTransform("unknown_part", transforms).has_value());
}

TEST_CASE(assemblyResetsAttachmentsWhenSlotsChange)
{
    Assembly assembly;
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
    });

    CHECK(assembly.attach("crankshaft", 0));

    assembly.setSlots({});

    CHECK(assembly.slots().empty());
    CHECK(!assembly.isAttached("crankshaft"));
}

TEST_CASE(assemblyReportsProgressAndUnattachedPartsInSlotOrder)
{
    Assembly assembly;
    CHECK(!assembly.isComplete());
    assembly.setSlots({
        makeSlot("crankshaft", "cylinder_block", glm::vec3(0.0f)),
        makeSlot("oil_pan", "cylinder_block", glm::vec3(0.0f)),
    });

    CHECK(assembly.attachedCount() == 0);
    const std::vector<PartId> bothParts{"crankshaft", "oil_pan"};
    CHECK(assembly.unattachedParts() == bothParts);

    CHECK(assembly.attach("oil_pan", 1));
    CHECK(assembly.attachedCount() == 1);
    CHECK(!assembly.isComplete());
    const std::vector<PartId> crankshaftOnly{"crankshaft"};
    CHECK(assembly.unattachedParts() == crankshaftOnly);

    CHECK(assembly.attach("crankshaft", 0));
    CHECK(assembly.isComplete());
    CHECK(assembly.unattachedParts().empty());
}
