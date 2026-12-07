// 엔진 내부 관찰(X-ray): 외피 부품을 고르고, 켜고 끌 때 투명도가 부드럽게 바뀌는 정도를 계산한다. GL 없이 테스트한다.
#pragma once

#include <string_view>

constexpr float kXrayFadeSeconds = 0.35f;

bool isEngineShell(std::string_view partId);

class XrayFade {
public:
    void setEnabled(bool enabled) { enabled_ = enabled; }
    void update(float deltaSeconds);

    bool enabled() const { return enabled_; }
    float amount() const;

private:
    bool enabled_ = false;
    float progress_ = 0.0f;
};
