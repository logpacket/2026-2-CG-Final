#include "exhibition/exhibits/EngineAnimationMeshes.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"

#include <glm/vec3.hpp>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

constexpr float kFallbackBoxMeters = 1.0f;

MeshData loadObjects(const std::string& relativePath, std::initializer_list<std::string> objectNames)
{
    const std::string path = assetPath(relativePath);
    std::ifstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error(path + ": cannot open file");
    }

    std::stringstream filtered;
    std::string line;
    std::string currentObject;

    bool selected = false;
    bool hasFaces = false;

    while (std::getline(file, line)) {
        std::istringstream input(line);
        std::string keyword;

        input >> keyword;

        if (keyword == "o") {
            input >> currentObject;

            selected = std::find(objectNames.begin(), objectNames.end(), currentObject) != objectNames.end();
        }

        // OBJ의 기존 정점 인덱스를 유지한다.
        if (keyword == "v" || keyword == "vt" || keyword == "vn") {
            filtered << line << '\n';
        } else if (keyword == "f" && selected) {
            filtered << line << '\n';
            hasFaces = true;
        } else {
            filtered << '\n';
        }
    }

    if (!hasFaces) {
        throw std::runtime_error(path + ": animation object not found");
    }

    return parseObj(filtered, path);
}

// 주의: 오브젝트 이름은 Blender 가 붙인 것이라 모델을 다시 내보내면 바뀔 수 있다. 못 찾으면 상자로 대신 그린다.
MeshData loadObjectsOrBox(const std::string& relativePath, std::initializer_list<std::string> objectNames)
{
    try {
        return loadObjects(relativePath, objectNames);
    } catch (const std::runtime_error& error) {
        std::fprintf(stderr, "[EngineAnimation] %s (drawing a box instead)\n", error.what());
        return makeBox(glm::vec3(kFallbackBoxMeters));
    }
}

}  // namespace

EngineAnimationMeshes::EngineAnimationMeshes()
    : piston(loadObjectsOrBox("models/piston_assembly.obj", {"Piston.003", "Pistion_Pin.003"})),
      connectingRod(loadObjectsOrBox("models/piston_assembly.obj", {"Connection_Rod.003"})),
      valve(loadObjectsOrBox("models/valve.obj", {"valve"})),
      valveSpring(loadObjectsOrBox("models/valve.obj", {"valveSpring"}))
{}
