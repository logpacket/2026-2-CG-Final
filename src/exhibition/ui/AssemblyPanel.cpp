// ImGui를 사용하여 조립 상태와 제어 위젯을 표시한다.
#include "exhibition/ui/AssemblyPanel.h"

#include <imgui.h>

#include <algorithm>

namespace ui {

void drawAssemblyPanel(
    const AssemblyPanelInfo& info,
    AssemblyPanelSettings& settings
)
{
    // 최초 실행 시 디버그 패널 아래에 조립 패널을 배치한다.
    ImGui::SetNextWindowPos(
        ImVec2(10.0f, 220.0f),
        ImGuiCond_FirstUseEver
    );

    // 패널의 초기 크기를 설정하고 이후에는 자유롭게 조절할 수 있도록 한다.
    ImGui::SetNextWindowSize(
        ImVec2(320.0f, 0.0f),
        ImGuiCond_FirstUseEver
    );

    if (ImGui::Begin("Assembly")) {

        // 전체 슬롯 중 조립된 슬롯의 비율을 계산한다.
        // 전체 슬롯이 0개일 경우 0으로 나누는 것을 방지한다.
        const float progress =
            info.totalSlots > 0
                ? std::clamp(
                      static_cast<float>(info.attachedSlots) /
                      static_cast<float>(info.totalSlots),
                      0.0f,
                      1.0f
                  )
                : 0.0f;

        // 현재 조립 진행률과 조립된 슬롯의 개수를 표시한다.
        ImGui::TextUnformatted("Assembly Progress");

        ImGui::Text(
            "%zu / %zu slots attached",
            info.attachedSlots,
            info.totalSlots
        );

        ImGui::ProgressBar(
            progress,
            ImVec2(-1.0f, 0.0f)
        );

        // 모든 슬롯의 조립이 완료되면 완료 메시지를 표시한다.
        if (info.totalSlots > 0 &&
            info.attachedSlots == info.totalSlots) {
            ImGui::TextColored(
                ImVec4(0.35f, 0.85f, 0.45f, 1.0f),
                "Assembly Complete!"
            );
        }

        ImGui::Separator();
        ImGui::Spacing();

        // 아직 조립되지 않은 부품의 목록을 표시한다.
        ImGui::TextUnformatted("Remaining Parts");

        if (info.totalSlots == 0) {
            ImGui::TextDisabled("No assembly data");
        }
        else if (info.remainingParts.empty()) {
            ImGui::TextDisabled("No remaining parts");
        }
        else {
            for (const auto& part : info.remainingParts) {
                ImGui::BulletText("%s", part.c_str());
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 분해 정도를 0부터 1 사이의 값으로 조절한다.
        ImGui::TextUnformatted("Exploded View");

        // 슬라이더가 패널의 가로 영역을 모두 사용하도록 설정한다.
        ImGui::SetNextItemWidth(-1.0f);

        ImGui::SliderFloat(
            "##ExplodedAmount",
            &settings.explodedAmount,
            0.0f,
            1.0f,
            "%.2f"
        );

        ImGui::TextDisabled("0: Assembled");
        ImGui::TextDisabled("1: Fully exploded");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 자동 조립 버튼을 누르면 App에 조립을 요청한다.
        if (ImGui::Button(
                "Auto Assemble",
                ImVec2(-1.0f, 32.0f)
            )) {
            settings.autoAssembleRequested = true;
        }

        // 전체 분해 버튼을 누르면 App에 분해를 요청한다.
        if (ImGui::Button(
                "Disassemble All",
                ImVec2(-1.0f, 32.0f)
            )) {
            settings.disassembleAllRequested = true;
        }
    }

    ImGui::End();
}

}  // namespace ui