#include "engine/interaction/PartDragger.h"

void PartDragger::grab(std::size_t index, const glm::vec3& grabPointWorld, const glm::vec3& partPosition)
{
    index_ = index;
    grabHeight_ = grabPointWorld.y;
    offsetFromGrabPoint_ = partPosition - grabPointWorld;
}

void PartDragger::release()
{
    index_.reset();
}

std::optional<glm::vec3> PartDragger::dragTo(const Ray& cursorRay) const
{
    if (!index_.has_value()) {
        return std::nullopt;
    }
    const std::optional<float> t = intersectHorizontalPlane(cursorRay, grabHeight_);
    if (!t.has_value()) {
        return std::nullopt;
    }
    return cursorRay.at(*t) + offsetFromGrabPoint_;
}
