#include "engine/interaction/PartDragger.h"

void PartDragger::grab(const glm::vec3& grabPointWorld, const glm::vec3& partPositionWorld)
{
    isGrabbing_ = true;
    grabHeight_ = grabPointWorld.y;
    offsetFromGrabPoint_ = partPositionWorld - grabPointWorld;
}

void PartDragger::release()
{
    isGrabbing_ = false;
}

std::optional<glm::vec3> PartDragger::dragTo(const Ray& cursorRay) const
{
    if (!isGrabbing_) {
        return std::nullopt;
    }
    const std::optional<float> t = intersectHorizontalPlane(cursorRay, grabHeight_);
    if (!t.has_value()) {
        return std::nullopt;
    }
    return cursorRay.at(*t) + offsetFromGrabPoint_;
}
