// MeshData 를 GPU 버퍼(VAO · VBO · EBO)에 올리고 그린다.
#pragma once

#include "core/geometry/MeshData.h"
#include "core/math/Aabb.h"

#include <glad/glad.h>

constexpr GLuint kPositionAttribute = 0;
constexpr GLuint kNormalAttribute = 1;
constexpr GLuint kUvAttribute = 2;

class Mesh {
public:
    explicit Mesh(const MeshData& data);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;

    // 모델 공간의 경계 상자. 그림자 맵에 그릴 물체를 고를 때 쓴다.
    const Aabb& localBounds() const { return localBounds_; }

private:
    void release();

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
    Aabb localBounds_;
};
