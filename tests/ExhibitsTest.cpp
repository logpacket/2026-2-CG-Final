#include "exhibition/exhibits/Exhibits.h"

#include "core/AssetPath.h"
#include "TestFramework.h"

#include <filesystem>

TEST_CASE(exhibitSpecsPointToExistingModels)
{
    for (const ExhibitSpec& spec : exhibitSpecs()) {
        if (!std::filesystem::is_regular_file(assetPath(spec.objPath))) {
            test::reportFailure(__FILE__, __LINE__, spec.objPath + " does not exist");
        }
    }
}
