// 엔진 부품의 조립 순서와 상대 자세, 분해 방향을 설정한다.
#include "exhibition/exhibits/AssemblySlots.h"

#include "exhibition/exhibits/PartIds.h"

std::vector<AssemblySlot> assemblySlots()
{
    // OBJ가 공통 조립 좌표계를 유지하므로 상대 자세는 단위 변환으로 설정한다.
    return {
        {kCrankshaftId, kCylinderBlockId, Transform{}, {0.0f, -1.0f, 0.0f}},
        {kPistonAssemblyId, kCrankshaftId, Transform{}, {0.0f, 1.0f, 0.0f}},
        {kOilPanId, kCylinderBlockId, Transform{}, {0.0f, -1.0f, 0.0f}},
        {kCylinderHeadId, kCylinderBlockId, Transform{}, {0.0f, 1.0f, 0.0f}},
        {kValveId, kCylinderHeadId, Transform{}, {0.0f, 1.0f, 0.0f}},
        {kCamshaftId, kCylinderHeadId, Transform{}, {0.0f, 1.0f, 0.0f}},
        {kSparkPlugId, kCylinderHeadId, Transform{}, {0.0f, 1.0f, 0.0f}},
        {kIntakeManifoldId, kCylinderHeadId, Transform{}, {-1.0f, 0.0f, 0.0f}},
        {kExhaustManifoldId, kCylinderHeadId, Transform{}, {1.0f, 0.0f, 0.0f}},
        {kHeadCapId, kCylinderHeadId, Transform{}, {0.0f, 1.0f, 0.0f}},
    };
}