// 엔진 부품의 조립 순서와 상대 자세, 분해 방향을 설정한다.
#include "exhibition/exhibits/AssemblySlots.h"

std::vector<AssemblySlot> assemblySlots()
{
    // OBJ가 공통 조립 좌표계를 유지하므로 상대 자세는 단위 변환으로 설정한다.
    return {
        {"crankshaft", "cylinder_block", Transform{}, {0.0f, -1.0f, 0.0f}},
        {"piston_assembly", "crankshaft", Transform{}, {0.0f, 1.0f, 0.0f}},
        {"oil_pan", "cylinder_block", Transform{}, {0.0f, -1.0f, 0.0f}},
        {"cylinder_head", "cylinder_block", Transform{}, {0.0f, 1.0f, 0.0f}},
        {"valve", "cylinder_head", Transform{}, {0.0f, 1.0f, 0.0f}},
        {"camshaft", "cylinder_head", Transform{}, {0.0f, 1.0f, 0.0f}},
        {"spark_plug", "cylinder_head", Transform{}, {0.0f, 1.0f, 0.0f}},
        {"intake_manifold", "cylinder_head", Transform{}, {-1.0f, 0.0f, 0.0f}},
        {"exhaust_manifold", "cylinder_head", Transform{}, {1.0f, 0.0f, 0.0f}},
        {"head_cap", "cylinder_head", Transform{}, {0.0f, 1.0f, 0.0f}},
    };
}