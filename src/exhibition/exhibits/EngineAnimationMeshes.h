#pragma once

#include "core/geometry/MeshData.h"
#include "engine/gfx/Mesh.h"

#include <string>

MeshData loadEngineExhibitMesh(const std::string& partId, const std::string& objPath);

struct EngineAnimationMeshes {
    EngineAnimationMeshes();

    Mesh piston;
    Mesh connectingRod;
    Mesh valve;
    Mesh valveSpring;
};