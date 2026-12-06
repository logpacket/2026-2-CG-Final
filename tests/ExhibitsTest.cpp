#include "exhibition/exhibits/Exhibits.h"

#include "core/AssetPath.h"
#include "engine/interaction/Assembly.h"
#include "TestFramework.h"

#include <filesystem>
#include <set>

TEST_CASE(exhibitSpecsPointToExistingModels)
{
    for (const ExhibitSpec& spec : exhibitSpecs()) {
        if (!std::filesystem::is_regular_file(assetPath(spec.objPath))) {
            test::reportFailure(__FILE__, __LINE__, spec.objPath + " does not exist");
        }
    }
}

TEST_CASE(exhibitSpecsHaveNonEmptyIds)
{
    for (const ExhibitSpec& spec : exhibitSpecs()) {
        CHECK(!spec.id.empty());
    }
}

TEST_CASE(exhibitSpecsHaveUniqueIds)
{
    std::set<PartId> ids;

    for (const ExhibitSpec& spec : exhibitSpecs()) {
        CHECK(ids.insert(spec.id).second);
    }
}