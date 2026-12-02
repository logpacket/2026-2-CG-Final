#include "engine/gfx/Shader.h"

#include "engine/gfx/GlCheck.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

std::string readFile(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error(path + ": cannot open shader file");
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

std::string fileName(const std::string& path)
{
    return std::filesystem::path(path).filename().string();
}

std::string shaderLog(GLuint shader)
{
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length), '\0');
    if (length > 0) {
        glGetShaderInfoLog(shader, length, nullptr, log.data());
    }
    return log;
}

std::string programLog(GLuint program)
{
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length), '\0');
    if (length > 0) {
        glGetProgramInfoLog(program, length, nullptr, log.data());
    }
    return log;
}

// 컴파일한 셰이더 단계(vert 또는 frag) 하나를 소유한다. 링크에만 잠깐 쓰고 범위를 벗어나면 지운다.
// 주의: 생성자가 예외를 던지면 소멸자가 불리지 않으므로, 실패할 때는 생성자 안에서 직접 지운다.
class ShaderStage {
public:
    ShaderStage(GLenum stage, const std::string& path)
    {
        const std::string source = readFile(path);
        const char* text = source.c_str();
        id_ = glCreateShader(stage);
        glShaderSource(id_, 1, &text, nullptr);
        glCompileShader(id_);

        GLint compiled = GL_FALSE;
        glGetShaderiv(id_, GL_COMPILE_STATUS, &compiled);
        if (compiled == GL_FALSE) {
            const std::string log = shaderLog(id_);
            glDeleteShader(id_);
            throw std::runtime_error(path + ": shader compile failed\n" + log);
        }
    }
    ~ShaderStage() { glDeleteShader(id_); }

    ShaderStage(const ShaderStage&) = delete;
    ShaderStage& operator=(const ShaderStage&) = delete;
    ShaderStage(ShaderStage&&) = delete;
    ShaderStage& operator=(ShaderStage&&) = delete;

    GLuint id() const { return id_; }

private:
    GLuint id_ = 0;
};

// 두 단계를 링크한 프로그램을 돌려준다. 단계 객체는 부른 쪽이 계속 소유한다.
GLuint linkProgram(const ShaderStage& vertex, const ShaderStage& fragment, const std::string& name)
{
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex.id());
    glAttachShader(program, fragment.id());
    glLinkProgram(program);
    // 링크가 끝나면 단계 객체는 필요 없으므로 떼어 둔다. 지우는 것은 ShaderStage 소멸자가 한다.
    glDetachShader(program, vertex.id());
    glDetachShader(program, fragment.id());

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        const std::string log = programLog(program);
        glDeleteProgram(program);
        throw std::runtime_error(name + ": shader link failed\n" + log);
    }
    return program;
}

}  // namespace

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
    : name_(fileName(vertexPath) + " + " + fileName(fragmentPath))
{
    const ShaderStage vertex(GL_VERTEX_SHADER, vertexPath);
    const ShaderStage fragment(GL_FRAGMENT_SHADER, fragmentPath);
    program_ = linkProgram(vertex, fragment, name_);
    findUniforms();
    VE_GL_CHECK();
}

Shader::~Shader()
{
    glDeleteProgram(program_);
}

Shader::Shader(Shader&& other) noexcept
    : program_(std::exchange(other.program_, 0)), name_(std::move(other.name_)),
      uniformLocations_(std::move(other.uniformLocations_)), warnedNames_(std::move(other.warnedNames_))
{}

Shader& Shader::operator=(Shader&& other) noexcept
{
    if (this != &other) {
        glDeleteProgram(program_);
        program_ = std::exchange(other.program_, 0);
        name_ = std::move(other.name_);
        uniformLocations_ = std::move(other.uniformLocations_);
        warnedNames_ = std::move(other.warnedNames_);
    }
    return *this;
}

void Shader::bind() const
{
    glUseProgram(program_);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value)
{
    glProgramUniformMatrix4fv(program_, location(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat3(const std::string& name, const glm::mat3& value)
{
    glProgramUniformMatrix3fv(program_, location(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& name, const glm::vec3& value)
{
    glProgramUniform3fv(program_, location(name), 1, glm::value_ptr(value));
}

void Shader::setFloat(const std::string& name, float value)
{
    glProgramUniform1f(program_, location(name), value);
}

void Shader::setInt(const std::string& name, int value)
{
    glProgramUniform1i(program_, location(name), value);
}

// glGetUniformLocation 은 문자열 검색이라 매 프레임 부르지 않도록 링크 직후 모두 찾아 둔다.
void Shader::findUniforms()
{
    GLint count = 0;
    glGetProgramiv(program_, GL_ACTIVE_UNIFORMS, &count);
    GLint maxLength = 0;
    glGetProgramiv(program_, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);
    std::string buffer(static_cast<std::size_t>(maxLength), '\0');
    for (GLint i = 0; i < count; ++i) {
        GLsizei length = 0;
        GLint size = 0;
        GLenum type = 0;
        glGetActiveUniform(program_, static_cast<GLuint>(i), maxLength, &length, &size, &type, buffer.data());
        const std::string uniformName = buffer.substr(0, static_cast<std::size_t>(length));
        uniformLocations_.emplace_back(uniformName, glGetUniformLocation(program_, uniformName.c_str()));
    }
}

GLint Shader::location(const std::string& name) const
{
    for (const auto& [uniformName, uniformLocation] : uniformLocations_) {
        if (uniformName == name) {
            return uniformLocation;
        }
    }
    // 셰이더가 쓰지 않는 uniform 은 컴파일러가 지운다. 오류는 아니지만 이름 오타일 수 있다.
    if (std::find(warnedNames_.begin(), warnedNames_.end(), name) == warnedNames_.end()) {
        warnedNames_.push_back(name);
        std::fprintf(stderr, "[Shader] %s: uniform '%s' is not used\n", name_.c_str(), name.c_str());
    }
    return -1;  // glProgramUniform* 은 위치 -1 을 받으면 아무것도 하지 않는다
}
