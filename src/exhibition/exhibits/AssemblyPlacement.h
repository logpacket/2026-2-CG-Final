// 조립 배치: 끌고 있는 부품을 붙일 조립 슬롯을 고르고, 붙였을 때 조립체의 부품들이 놓일 자세를 계산한다.
#pragma once

#include "core/math/Ray.h"
#include "engine/interaction/Assembly.h"
#include "engine/scene/Transform.h"
#include "exhibition/exhibits/ExhibitSet.h"

#include <cstddef>
#include <optional>
#include <vector>

std::vector<std::size_t> assemblyGroupIndices(const ExhibitSet& exhibits, const Assembly& assembly,
                                              const PartId& partId);

std::optional<std::size_t> findAssemblySlot(const ExhibitSet& exhibits, const Assembly& assembly,
                                            std::size_t partIndex, const Ray& cursorRay);

// 주의: 조립체가 원래 가장 낮던 높이 아래로 내려가지 않도록 조립체를 통째로 들어 올린다.
std::optional<std::vector<Transform>> assembledTransforms(const ExhibitSet& exhibits,
                                                          const Assembly& assembly, std::size_t partIndex,
                                                          std::size_t slotIndex);
