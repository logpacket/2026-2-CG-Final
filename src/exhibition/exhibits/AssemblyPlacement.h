// 조립 배치: 끌고 있는 부품을 붙일 조립 슬롯을 고르고, 붙였을 때 조립체의 부품들이 놓일 자세를 계산한다.
#pragma once

#include "core/math/Ray.h"
#include "engine/interaction/Assembly.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/ExhibitSet.h"

#include <cstddef>
#include <optional>
#include <vector>

// partId 와 같은 조립체에 묶인 부품들의 번호 (partId 자신 포함).
std::vector<std::size_t> assemblyGroupIndices(const ExhibitSet& exhibits, const Assembly& assembly,
                                              const PartId& partId);

// 커서가 가리키는 바닥(또는 부모 부품 높이의 평면) 위치에서 partIndex 부품을 붙일 빈 슬롯.
std::optional<std::size_t> findAssemblySlot(const ExhibitSet& exhibits, const Assembly& assembly,
                                            std::size_t partIndex, const Ray& cursorRay);

// partIndex 부품을 slotIndex 에 붙였을 때 모든 부품의 자세 (조립체가 아닌 부품은 지금 자세 그대로).
// 붙일 수 없으면 비어 있다.
// 주의: 조립체가 원래 가장 낮던 높이 아래로 내려가지 않도록 조립체를 통째로 들어 올린다.
std::optional<std::vector<Transform>> assembledTransforms(const ExhibitSet& exhibits,
                                                          const Assembly& assembly, std::size_t partIndex,
                                                          std::size_t slotIndex);
