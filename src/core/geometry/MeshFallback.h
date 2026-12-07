// 모델을 읽지 못하면 오류를 로그로 남기고 상자로 대신한다. 파일 하나가 빠져도 프로그램은 뜬다.
#pragma once

#include "core/geometry/MeshData.h"
#include "core/geometry/Primitives.h"

#include <glm/vec3.hpp>

#include <cstdio>
#include <stdexcept>

constexpr float kFallbackBoxMeters = 1.0f;

template <typename LoadMesh> MeshData loadOrFallbackBox(const char* logTag, LoadMesh&& loadMesh)
{
    try {
        return loadMesh();
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[%s] %s (drawing a box instead)\n", logTag, error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}
