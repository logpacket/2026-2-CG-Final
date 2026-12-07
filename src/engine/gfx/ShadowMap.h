// 그림자 맵: 광원마다 한 장씩, 광원에서 본 깊이를 담는 깊이 텍스처 배열(GL_TEXTURE_2D_ARRAY)과 거기에 그리는 FBO.
#pragma once

#include <glad/glad.h>

// 주의: 셰이더에서는 sampler2DArrayShadow 로 읽는다 (비교 모드가 켜져 있어 깊이 대신 0~1 가시성이 나온다).
//       맵 밖은 테두리 깊이 1 로 두어 그림자가 아닌 것으로 본다.
class ShadowMap {
public:
    ShadowMap(int size, int layerCount);
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;
    ShadowMap(ShadowMap&& other) noexcept;
    ShadowMap& operator=(ShadowMap&& other) noexcept;

    // layer 번째 장에 깊이를 그리도록 FBO 를 묶고 뷰포트를 맞춘다. 다 그리면 기본 프레임버퍼(0)를 다시 묶는다.
    void bindLayerForWriting(int layer) const;
    void bindForReading(int unit) const;

    int size() const { return size_; }
    int layerCount() const { return layerCount_; }

private:
    void release();

    GLuint texture_ = 0;
    GLuint framebuffer_ = 0;
    int size_ = 0;
    int layerCount_ = 0;
};
