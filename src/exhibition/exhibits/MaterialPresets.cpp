#include "exhibition/exhibits/MaterialPresets.h"

#include <glm/vec3.hpp>

namespace {

// 모든 부품은 금속이므로 metallic 은 항상 1 이다.
// 가공된 강철은 꽤 매끈하므로 roughness 는 0.1 ~ 0.3 으로 둔다 (0 이면 비현실적인 거울이 된다).
Material metal(const glm::vec3& baseColor, float roughness)
{
    Material material;
    material.baseColor = baseColor;
    material.metallic = 1.0f;
    material.roughness = roughness;
    return material;
}

}  // namespace

Material darkGrayMetalMaterial()
{
    return metal({0.32f, 0.32f, 0.34f}, 0.25f);
}

// 세라믹의 상아색에 회색을 섞어 어둡게 한 색
Material darkCeramicMetalMaterial()
{
    return metal({0.60f, 0.58f, 0.54f}, 0.30f);
}

Material grayMetalMaterial()
{
    return metal({0.52f, 0.53f, 0.55f}, 0.22f);
}

// 금속은 반사율이 0 에 가까울 수 없지만, 전시용으로 거의 검게 보이도록 아주 낮게 둔다.
Material blackMetalMaterial()
{
    return metal({0.08f, 0.08f, 0.09f}, 0.30f);
}

// 거칠기를 낮춰 하이라이트가 작고 강하게 맺히고, 하늘·바닥의 경계가 또렷하게 비친다.
Material polishedSteelMaterial()
{
    return metal({0.66f, 0.67f, 0.68f}, 0.10f);
}
