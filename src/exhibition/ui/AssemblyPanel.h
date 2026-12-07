// 조립 패널: 조립 진행도, 미조립 부품 목록과 조립 제어 기능
#pragma once

#include "exhibition/exhibits/EngineAnimation.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ui {

struct AssemblyPanelInfo {
    std::size_t attachedSlots = 0;
    std::size_t totalSlots = 0;

    std::vector<std::string> remainingParts;

    bool engineRunning = false;
    bool engineCanStart = false;
};

struct AssemblyPanelSettings {
    float explodedAmount = 0.0f;

    bool autoAssembleRequested = false;
    bool disassembleAllRequested = false;

    bool xrayEnabled = false;

    float rpm = kDefaultEngineRpm;
    bool startEngineRequested = false;
    bool stopEngineRequested = false;
};

void drawAssemblyPanel(const AssemblyPanelInfo& info, AssemblyPanelSettings& settings);

}  // namespace ui
