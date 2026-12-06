#include "engine/gfx/Texture.h"

#include "engine/gfx/GlCheck.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <istream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

constexpr int kMaxChannelValue = 255;

struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgb;  // 위쪽 줄부터, 픽셀마다 R G B
};

// 헤더의 다음 숫자를 읽는다. 공백과 '#' 부터 줄 끝까지의 주석은 건너뛴다.
int readHeaderNumber(std::istream& in, const std::string& path)
{
    while (true) {
        in >> std::ws;
        if (in.peek() != '#') {
            break;
        }
        std::string comment;
        std::getline(in, comment);
    }
    int value = 0;
    if (!(in >> value) || value <= 0) {
        throw std::runtime_error(path + ": broken PPM header");
    }
    return value;
}

Image loadPpm(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error(path + ": cannot open texture");
    }
    std::string magic;
    in >> magic;
    if (magic != "P6") {
        throw std::runtime_error(path + ": only binary PPM (P6) is supported");
    }
    Image image;
    image.width = readHeaderNumber(in, path);
    image.height = readHeaderNumber(in, path);
    if (readHeaderNumber(in, path) != kMaxChannelValue) {
        throw std::runtime_error(path + ": only 8-bit PPM (max value 255) is supported");
    }
    in.get();  // 헤더와 픽셀 데이터 사이의 공백 한 글자

    const std::size_t byteCount =
        static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3;
    image.rgb.resize(byteCount);
    in.read(reinterpret_cast<char*>(image.rgb.data()),  // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)
            static_cast<std::streamsize>(byteCount));
    if (static_cast<std::size_t>(in.gcount()) != byteCount) {
        throw std::runtime_error(path + ": PPM pixel data is shorter than its header says");
    }
    return image;
}

}  // namespace

Texture::Texture(const std::string& ppmPath)
{
    const Image image = loadPpm(ppmPath);

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    // 한 줄이 4 바이트 배수가 아닐 수 있으므로(RGB 3 바이트 × 너비) 줄 맞춤을 1 로 두고, 올린 뒤 기본값으로 돌린다.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, image.width, image.height, 0, GL_RGB, GL_UNSIGNED_BYTE,
                 image.rgb.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    VE_GL_CHECK();
}

Texture::~Texture()
{
    release();
}

Texture::Texture(Texture&& other) noexcept : texture_(std::exchange(other.texture_, 0)) {}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other) {
        release();
        texture_ = std::exchange(other.texture_, 0);
    }
    return *this;
}

void Texture::bind(int unit) const
{
    glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, texture_);
}

void Texture::release()
{
    glDeleteTextures(1, &texture_);
}
