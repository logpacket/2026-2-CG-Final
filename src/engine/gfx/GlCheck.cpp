#include "engine/gfx/GlCheck.h"

#include <glad/glad.h>

#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <utility>

namespace {

const char* errorName(GLenum error)
{
    switch (error) {
        case GL_INVALID_ENUM:
            return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:
            return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION:
            return "GL_INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            return "GL_INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY:
            return "GL_OUT_OF_MEMORY";
        default:
            return "unknown GL error";
    }
}

}  // namespace

void checkGlErrors(const char* file, int line)
{
    static std::set<std::pair<std::string, int>> reported;
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        if (reported.emplace(file, line).second) {
            const std::string name = std::filesystem::path(file).filename().string();
            std::fprintf(stderr, "[GL] %s at %s:%d\n", errorName(error), name.c_str(), line);
        }
    }
}
