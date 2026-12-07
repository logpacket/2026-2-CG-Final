#include "exhibition/exhibits/EngineAnimationMeshes.h"

#include "core/AssetPath.h"
#include "core/geometry/ObjLoader.h"
#include "core/geometry/Primitives.h"
#include "exhibition/exhibits/EngineAnimation.h"
#include "exhibition/exhibits/Exhibits.h"

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cstdint>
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

// 복제된 메시의 정점과 삼각형 인덱스를 하나의 메시로 합친다.
void appendTransformedMesh(MeshData& destination, const MeshData& source, const glm::mat4& transform)
{
    const auto vertexOffset = static_cast<std::uint32_t>(destination.vertices.size());

    const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(transform)));

    destination.vertices.reserve(destination.vertices.size() + source.vertices.size());

    destination.indices.reserve(destination.indices.size() + source.indices.size());

    for (const Vertex& vertex : source.vertices) {
        Vertex transformed = vertex;

        transformed.position = glm::vec3(transform * glm::vec4(vertex.position, 1.0f));

        transformed.normal = glm::normalize(normalMatrix * vertex.normal);

        destination.vertices.push_back(transformed);
    }

    for (const std::uint32_t index : source.indices) {
        destination.indices.push_back(vertexOffset + index);
    }
}

MeshData loadPistonAssembly(const std::string& objPath, const InlineFourEngineMotion& motion)
{
    const MeshData piston = loadObjects(objPath, {"Piston.003", "Pistion_Pin.003"});

    const MeshData connectingRod = loadObjects(objPath, {"Connection_Rod.003"});

    MeshData result;

    for (const CylinderMotion& cylinder : motion.cylinders) {
        appendTransformedMesh(result, piston, cylinder.piston);

        appendTransformedMesh(result, connectingRod, cylinder.connectingRod);
    }

    return result;
}

MeshData loadValveAssembly(const std::string& objPath, const InlineFourEngineMotion& motion)
{
    const MeshData valve = loadObjects(objPath, {"valve"});

    const MeshData spring = loadObjects(objPath, {"valveSpring"});

    MeshData result;

    for (const ValveMotion& placement : motion.valves) {
        appendTransformedMesh(result, valve, placement.valve);

        appendTransformedMesh(result, spring, placement.spring);
    }

    return result;
}

MeshData loadCamshaftAssembly(const std::string& objPath, const InlineFourEngineMotion& motion)
{
    const MeshData camshaft = loadObj(assetPath(objPath));

    MeshData result;

    for (const glm::mat4& transform : motion.camshafts) {
        appendTransformedMesh(result, camshaft, transform);
    }

    return result;
}

MeshData loadSparkPlugAssembly(const std::string& objPath, const InlineFourEngineMotion& motion)
{
    const MeshData sparkPlug = loadObj(assetPath(objPath));

    MeshData result;

    for (const glm::mat4& transform : motion.sparkPlugs) {
        appendTransformedMesh(result, sparkPlug, transform);
    }

    return result;
}

// 부품의 OBJ 경로는 Exhibits.cpp 한 곳에만 적는다.
std::string objPathOf(const std::string& partId)
{
    for (const ExhibitSpec& spec : exhibitSpecs()) {
        if (spec.id == partId) {
            return spec.objPath;
        }
    }
    throw std::runtime_error("exhibit '" + partId + "' is not listed");
}

MeshData fallbackBox(const std::runtime_error& error)
{
    std::fprintf(stderr, "[EngineAnimation] %s (drawing a box instead)\n", error.what());
    return makeBox(glm::vec3(kFallbackBoxMeters));
}

// 주의: 오브젝트 이름은 Blender 가 붙인 것이라 모델을 다시 내보내면 바뀔 수 있다. 못 찾으면 상자로 대신 그린다.
MeshData loadPartObjectsOrBox(const std::string& partId, std::initializer_list<std::string> objectNames)
{
    try {
        return loadObjects(objPathOf(partId), objectNames);
    } catch (const std::runtime_error& error) {
        return fallbackBox(error);
    }
}

MeshData loadPartOrBox(const std::string& partId)
{
    try {
        return loadObj(assetPath(objPathOf(partId)));
    } catch (const std::runtime_error& error) {
        return fallbackBox(error);
    }
}

}  // namespace

MeshData loadEngineExhibitMesh(const std::string& partId, const std::string& objPath)
{
    const InlineFourEngineMotion motion = calculateInlineFourEngineMotion(0.0f);

    if (partId == "piston_assembly") {
        return loadPistonAssembly(objPath, motion);
    }

    if (partId == "valve") {
        return loadValveAssembly(objPath, motion);
    }

    if (partId == "camshaft") {
        return loadCamshaftAssembly(objPath, motion);
    }

    if (partId == "spark_plug") {
        return loadSparkPlugAssembly(objPath, motion);
    }

    return loadObj(assetPath(objPath));
}

EngineAnimationMeshes::EngineAnimationMeshes()
    : piston(loadPartObjectsOrBox("piston_assembly", {"Piston.003", "Pistion_Pin.003"})),
      connectingRod(loadPartObjectsOrBox("piston_assembly", {"Connection_Rod.003"})),
      valve(loadPartObjectsOrBox("valve", {"valve"})),
      valveSpring(loadPartObjectsOrBox("valve", {"valveSpring"})), camshaft(loadPartOrBox("camshaft"))
{}
