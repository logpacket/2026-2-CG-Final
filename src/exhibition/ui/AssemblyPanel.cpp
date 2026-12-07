// ImGui를 사용하여 조립 상태와 제어 위젯을 표시한다.
#include "exhibition/ui/AssemblyPanel.h"

#include <imgui.h>

#include <algorithm>

namespace ui {

void drawAssemblyPanel(const AssemblyPanelInfo& info, AssemblyPanelSettings& settings)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 220.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Assembly")) {
        const float progress =
            info.totalSlots > 0
                ? std::clamp(static_cast<float>(info.attachedSlots) / static_cast<float>(info.totalSlots),
                             0.0f, 1.0f)
                : 0.0f;

        ImGui::TextUnformatted("Assembly Progress");
        ImGui::Text("%zu / %zu slots attached", info.attachedSlots, info.totalSlots);
        ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f));

        if (info.totalSlots > 0 && info.attachedSlots == info.totalSlots) {
            ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.45f, 1.0f), "Assembly Complete!");
        }

        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("Remaining Parts");

        if (info.totalSlots == 0) {
            ImGui::TextDisabled("No assembly data");
        } else if (info.remainingParts.empty()) {
            ImGui::TextDisabled("No remaining parts");
        } else {
            for (const auto& part : info.remainingParts) {
                ImGui::BulletText("%s", part.c_str());
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 엔진 구동 중에는 조립 및 분해 조작을 제한한다.
        ImGui::BeginDisabled(info.engineRunning);

        ImGui::TextUnformatted("Exploded View");
        ImGui::SetNextItemWidth(-1.0f);

        ImGui::SliderFloat("##ExplodedAmount", &settings.explodedAmount, 0.0f, 1.0f, "%.2f",
                           ImGuiSliderFlags_NoInput);

        ImGui::TextDisabled("0: Assembled");
        ImGui::TextDisabled("1: Fully exploded");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Auto Assemble", ImVec2(-1.0f, 32.0f))) {
            settings.autoAssembleRequested = true;
        }

        if (ImGui::Button("Disassemble All", ImVec2(-1.0f, 32.0f))) {
            settings.disassembleAllRequested = true;
        }

        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("Inspection");
        ImGui::Checkbox("X-ray casing (X)", &settings.xrayEnabled);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextUnformatted("Engine Operation");

        if (info.engineRunning) {
            ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.45f, 1.0f), "Status: Running");
        } else {
            ImGui::TextDisabled("Status: Stopped");
        }

        ImGui::SetNextItemWidth(-1.0f);

        ImGui::SliderFloat("##EngineRPM", &settings.rpm, kMinEngineRpm, kMaxEngineRpm, "%.0f RPM",
                           ImGuiSliderFlags_NoInput);

        if (info.engineRunning) {
            if (ImGui::Button("Stop Engine", ImVec2(-1.0f, 32.0f))) {
                settings.stopEngineRequested = true;
            }
        } else {
            ImGui::BeginDisabled(!info.engineCanStart);

            if (ImGui::Button("Start Engine", ImVec2(-1.0f, 32.0f))) {
                settings.startEngineRequested = true;
            }

            ImGui::EndDisabled();

            if (!info.engineCanStart) {
                ImGui::TextDisabled("Complete assembly to start.");
                ImGui::TextDisabled("Set Exploded View to 0.");
            }
        }
    }

    ImGui::End();
}

}  // namespace ui
