// 엔진 부품의 조립 슬롯 데이터가 유효한지 검증한다.
#include "exhibition/exhibits/AssemblySlots.h"

#include "exhibition/exhibits/Exhibits.h"
#include "TestFramework.h"

#include <glm/geometric.hpp>

#include <set>

namespace {

constexpr std::size_t kExpectedSlotCount = 10;
constexpr double kEpsilon = 1e-5;

}  // namespace

TEST_CASE(assemblySlotsReferenceExistingParts)
{
    std::set<PartId> exhibitIds;

    for (const ExhibitSpec& spec : exhibitSpecs()) {
        exhibitIds.insert(spec.id);
    }

    for (const AssemblySlot& slot : assemblySlots()) {
        CHECK(exhibitIds.count(slot.partId) == 1);
        CHECK(exhibitIds.count(slot.parentId) == 1);
        CHECK(slot.partId != slot.parentId);
    }
}

TEST_CASE(assemblySlotsCoverAllRequiredParts)
{
    const auto slots = assemblySlots();
    std::set<PartId> partIds;

    CHECK(slots.size() == kExpectedSlotCount);

    for (const AssemblySlot& slot : slots) {
        CHECK(partIds.insert(slot.partId).second);
    }

    CHECK(partIds.count("gear") == 0);
    CHECK(partIds.count("cylinder_block") == 0);

    for (const ExhibitSpec& spec : exhibitSpecs()) {
        if (spec.id != "gear" && spec.id != "cylinder_block") {
            CHECK(partIds.count(spec.id) == 1);
        }
    }
}

TEST_CASE(assemblySlotsFollowParentOrder)
{
    std::set<PartId> assembledParts{"cylinder_block"};

    for (const AssemblySlot& slot : assemblySlots()) {
        CHECK(assembledParts.count(slot.parentId) == 1);
        CHECK(assembledParts.insert(slot.partId).second);
    }
}

TEST_CASE(assemblySlotsHaveNormalizedExplodeDirections)
{
    for (const AssemblySlot& slot : assemblySlots()) {
        CHECK_NEAR(glm::length(slot.explodeDirection), 1.0, kEpsilon);
    }
}