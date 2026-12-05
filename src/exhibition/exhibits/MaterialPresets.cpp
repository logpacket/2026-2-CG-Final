#include "exhibition/exhibits/MaterialPresets.h"

#include <glm/vec3.hpp>

namespace {

Material metal(const glm::vec3& baseColor, float roughness, float roughnessVariation)
{
    Material material;
    material.baseColor = baseColor;
    material.metallic = 1.0f;
    material.roughness = roughness;
    material.roughnessVariation = roughnessVariation;
    return material;
}

}  // namespace

Material metalGrayMaterial()
{
    return metal({0.62f, 0.63f, 0.65f}, 0.35f, 0.05f);
}

// 세라믹의 상아색(0.92, 0.91, 0.88)을 조금 어둡게 한 색. 주물 표면이라 얼룩을 조금 준다.
Material darkCeramicMetalMaterial()
{
    return metal({0.70f, 0.67f, 0.61f}, 0.45f, 0.08f);
}

Material lightGrayMetalMaterial()
{
    return metal({0.86f, 0.86f, 0.87f}, 0.30f, 0.03f);
}

Material darkGrayMetalMaterial()
{
    return metal({0.32f, 0.32f, 0.34f}, 0.45f, 0.05f);
}

// 거칠기를 낮춰 하이라이트가 작고 강하게 맺히고, 하늘·바닥의 경계가 또렷하게 비친다.
Material polishedSteelMaterial()
{
    return metal({0.80f, 0.81f, 0.82f}, 0.10f, 0.0f);
}
