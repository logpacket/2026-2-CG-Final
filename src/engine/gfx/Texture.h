// 이미지 파일을 GPU 텍스처(GL_TEXTURE_2D)로 올린다.
#pragma once

#include <glad/glad.h>

#include <string>

// 주의: 읽을 수 있는 형식은 압축 없는 PPM(P6, 채널당 8비트 RGB) 뿐이다. 허용 라이브러리에 이미지 디코더가 없어서
//       JPG/PNG 는 미리 PPM 으로 바꿔 둔다. 색은 sRGB 로 저장된 것으로 보고 GL_SRGB8 로 올리므로,
//       셰이더에서 읽으면 선형 색이 나온다. 가장자리는 거울 반복(GL_MIRRORED_REPEAT)이라 이어 붙여도 이음매가 덜 보인다.
//       파일이 없거나 형식이 틀리면 std::runtime_error 를 던진다.
class Texture {
public:
    explicit Texture(const std::string& ppmPath);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    // unit 번 텍스처 유닛에 바인딩한다 (0 = GL_TEXTURE0).
    void bind(int unit) const;

private:
    void release();

    GLuint texture_ = 0;
};
