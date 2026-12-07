#include "engine/gfx/ShadowMap.h"

#include "engine/gfx/GlCheck.h"

#include <cstdio>
#include <utility>

ShadowMap::ShadowMap(int size, int layerCount) : size_(size), layerCount_(layerCount)
{
    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture_);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, size, size, layerCount, 0, GL_DEPTH_COMPONENT,
                 GL_FLOAT, nullptr);
    // 선형 필터 + 비교 모드: 이웃 텍셀 4 개의 비교 결과를 섞어 주므로 경계가 조금 부드러워진다
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const GLfloat farthest[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, farthest);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);

    glGenFramebuffers(1, &framebuffer_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, texture_, 0, 0);
    glDrawBuffer(GL_NONE);  // 색은 쓰지 않는다
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::fprintf(stderr, "[ShadowMap] framebuffer is incomplete\n");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    VE_GL_CHECK();
}

ShadowMap::~ShadowMap()
{
    release();
}

ShadowMap::ShadowMap(ShadowMap&& other) noexcept
    : texture_(std::exchange(other.texture_, 0)), framebuffer_(std::exchange(other.framebuffer_, 0)),
      size_(other.size_), layerCount_(other.layerCount_)
{}

ShadowMap& ShadowMap::operator=(ShadowMap&& other) noexcept
{
    if (this != &other) {
        release();
        texture_ = std::exchange(other.texture_, 0);
        framebuffer_ = std::exchange(other.framebuffer_, 0);
        size_ = other.size_;
        layerCount_ = other.layerCount_;
    }
    return *this;
}

void ShadowMap::bindLayerForWriting(int layer) const
{
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, texture_, 0, layer);
    glViewport(0, 0, size_, size_);
}

void ShadowMap::bindForReading(int unit) const
{
    glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture_);
}

void ShadowMap::release()
{
    glDeleteFramebuffers(1, &framebuffer_);
    glDeleteTextures(1, &texture_);
    framebuffer_ = 0;
    texture_ = 0;
}
