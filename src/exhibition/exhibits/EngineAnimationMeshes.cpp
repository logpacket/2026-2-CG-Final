#include "exhibition/exhibits/EngineAnimationMeshes.h"

#include "core/AssetPath.h"
#include "core/geometry/MeshFallback.h"
#include "core/geometry/ObjLoader.h"
#include "exhibition/exhibits/EngineAnimation.h"
#include "exhibition/exhibits/Exhibits.h"
#include "exhibition/exhibits/PartIds.h"

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// 주의: 오브젝트 이름은 Blender 가 붙인 것이라 모델을 다시 내보내면 바뀔 수 있다. 못 찾으면 상자로 대신 그린다.
std::vector<std::string> pistonObjects()
{
    return {"Piston.003", "Pistion_Pin.003"};
}

std::vector<std::string> connectingRodObjects()
{
    return {"Connection_Rod.003"};
}

std::vector<std::string> valveObjects()
{
    return {"valve"};
}

std::vector<std::string> valveSpringObjects()
{
    return {"valveSpring"};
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
    const MeshData piston = loadObjObjects(assetPath(objPath), pistonObjects());

    const MeshData connectingRod = loadObjObjects(assetPath(objPath), connectingRodObjects());

    MeshData result;

    for (const CylinderMotion& cylinder : motion.cylinders) {
        appendTransformedMesh(result, piston, cylinder.piston);

        appendTransformedMesh(result, connectingRod, cylinder.connectingRod);
    }

    return result;
}

MeshData loadValveAssembly(const std::string& objPath, const InlineFourEngineMotion& motion)
{
    const MeshData valve = loadObjObjects(assetPath(objPath), valveObjects());

    const MeshData spring = loadObjObjects(assetPath(objPath), valveSpringObjects());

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

MeshData loadPartObjectsOrBox(const std::string& partId, const std::vector<std::string>& objectNames)
{
    return loadOrFallbackBox("EngineAnimation",
                             [&] { return loadObjObjects(assetPath(objPathOf(partId)), objectNames); });
}

MeshData loadPartOrBox(const std::string& partId)
{
    return loadOrFallbackBox("EngineAnimation", [&] { return loadObj(assetPath(objPathOf(partId))); });
}

}  // namespace

MeshData loadEngineExhibitMesh(const std::string& partId, const std::string& objPath)
{
    const InlineFourEngineMotion motion = calculateInlineFourEngineMotion(0.0f);

    if (partId == kPistonAssemblyId) {
        return loadPistonAssembly(objPath, motion);
    }

    if (partId == kValveId) {
        return loadValveAssembly(objPath, motion);
    }

    if (partId == kCamshaftId) {
        return loadCamshaftAssembly(objPath, motion);
    }

    if (partId == kSparkPlugId) {
        return loadSparkPlugAssembly(objPath, motion);
    }

    return loadObj(assetPath(objPath));
}

EngineAnimationMeshes::EngineAnimationMeshes()
    : piston(loadPartObjectsOrBox(kPistonAssemblyId, pistonObjects())),
      connectingRod(loadPartObjectsOrBox(kPistonAssemblyId, connectingRodObjects())),
      valve(loadPartObjectsOrBox(kValveId, valveObjects())),
      valveSpring(loadPartObjectsOrBox(kValveId, valveSpringObjects())), camshaft(loadPartOrBox(kCamshaftId))
{}

std::vector<MeshPiece> EngineAnimationMeshes::piecesOf(const std::string& partId, const Mesh& exhibitMesh,
                                                       const InlineFourEngineMotion& motion) const
{
    std::vector<MeshPiece> pieces;
    if (partId == kCrankshaftId) {
        pieces.push_back({&exhibitMesh, motion.crankshaft});
    } else if (partId == kPistonAssemblyId) {
        for (const CylinderMotion& cylinder : motion.cylinders) {
            pieces.push_back({&piston, cylinder.piston});
            pieces.push_back({&connectingRod, cylinder.connectingRod});
        }
    } else if (partId == kCamshaftId) {
        for (const glm::mat4& transform : motion.camshafts) {
            pieces.push_back({&camshaft, transform});
        }
    } else if (partId == kValveId) {
        for (const ValveMotion& placement : motion.valves) {
            pieces.push_back({&valve, placement.valve});
            pieces.push_back({&valveSpring, placement.spring});
        }
    } else {
        pieces.push_back({&exhibitMesh, glm::mat4(1.0f)});
    }
    return pieces;
}
