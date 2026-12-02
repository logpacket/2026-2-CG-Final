// vert/frag 셰이더 파일 두 개로 GL 프로그램을 만들고 uniform 값을 넣는다.
#pragma once

#include <glad/glad.h>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <utility>
#include <vector>

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void bind() const;

    void setMat4(const std::string& name, const glm::mat4& value);
    void setMat3(const std::string& name, const glm::mat3& value);
    void setVec3(const std::string& name, const glm::vec3& value);
    void setFloat(const std::string& name, float value);
    void setInt(const std::string& name, int value);

private:
    void findUniforms();
    GLint location(const std::string& name) const;

    GLuint program_ = 0;
    std::string name_;
    std::vector<std::pair<std::string, GLint>> uniformLocations_;
    mutable std::vector<std::string> warnedNames_;
};
