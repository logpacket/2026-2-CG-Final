#include "exhibition/exhibits/Exhibits.h"

#include "exhibition/exhibits/MaterialPresets.h"

// 첫째 줄(z = 0)은 처음부터 전시하던 부품, 둘째 줄(z = -7)은 나중에 모델링한 부품이다.
// 모든 부품은 금속이다. 따로 정하지 않은 부품은 kDarkGrayMetal 을 쓴다 (MaterialPresets.h).
std::vector<ExhibitSpec> exhibitSpecs()
{
    constexpr float kFrontRowZ = 0.0f;
    constexpr float kBackRowZ = -7.0f;
    return {
        {"models/gear.obj", kDarkGrayMetal, {-6.2f, kFrontRowZ}, 0.0f},
        {"models/crankshaft.obj", kDarkGrayMetal, {-2.8f, kFrontRowZ}, 0.0f},
        {"models/cylinder_block.obj", kDarkCeramicMetal, {1.0f, kFrontRowZ}, 0.0f},
        {"models/piston_assembly.obj", kGrayMetal, {4.7f, kFrontRowZ}, 0.0f},
        {"models/spark_plug.obj", kDarkGrayMetal, {6.9f, kFrontRowZ}, 0.0f},

        {"models/camSharft.obj", kDarkGrayMetal, {-7.0f, kBackRowZ}, 0.0f},
        {"models/cylinderHead.obj", kDarkCeramicMetal, {-4.8f, kBackRowZ}, 0.0f},
        {"models/headCap.obj", kDarkCeramicMetal, {-2.6f, kBackRowZ}, 0.0f},
        {"models/oilPan.obj", kBlackMetal, {0.0f, kBackRowZ}, 0.0f},
        {"models/IntakeManifold.obj", kPolishedSteel, {2.4f, kBackRowZ}, 0.0f},
        {"models/ExhaustManifold.obj", kPolishedSteel, {4.8f, kBackRowZ}, 0.0f},
        {"models/valve.obj", kDarkGrayMetal, {7.0f, kBackRowZ}, 0.0f},
    };
}
