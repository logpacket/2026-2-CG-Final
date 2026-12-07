#include "exhibition/exhibits/EngineAnimationMeshes.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"

#include <algorithm>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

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

}  // namespace

EngineAnimationMeshes::EngineAnimationMeshes()
    : piston(loadObjects("models/piston_assembly.obj", {"Piston.003", "Pistion_Pin.003"})),
      connectingRod(loadObjects("models/piston_assembly.obj", {"Connection_Rod.003"})),
      valve(loadObjects("models/valve.obj", {"valve"})),
      valveSpring(loadObjects("models/valve.obj", {"valveSpring"}))
{}