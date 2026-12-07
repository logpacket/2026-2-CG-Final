#include "exhibition/exhibits/EngineXray.h"

#include "exhibition/exhibits/PartIds.h"

#include <algorithm>
#include <array>

namespace {

constexpr std::array<std::string_view, 4> kShellPartIds = {kCylinderBlockId, kCylinderHeadId, kHeadCapId,
                                                           kOilPanId};

}  // namespace

bool isEngineShell(std::string_view partId)
{
    return std::find(kShellPartIds.begin(), kShellPartIds.end(), partId) != kShellPartIds.end();
}

void XrayFade::update(float deltaSeconds)
{
    const float step = std::max(deltaSeconds, 0.0f) / kXrayFadeSeconds;
    progress_ = std::clamp(progress_ + (enabled_ ? step : -step), 0.0f, 1.0f);
}

float XrayFade::amount() const
{
    return progress_ * progress_ * (3.0f - 2.0f * progress_);
}
