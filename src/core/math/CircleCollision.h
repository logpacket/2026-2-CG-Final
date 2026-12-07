// 바닥 평면(x, z)에서 움직이는 원(몸)을 벽 안쪽에 머물게 하고, 장애물 원 밖으로 밀어낸다.
#pragma once

#include <glm/vec2.hpp>

#include <limits>
#include <vector>

struct Circle {
    glm::vec2 center{0.0f};
    float radius = 0.0f;
};

struct CircleColliders {
    Circle boundary{glm::vec2(0.0f), std::numeric_limits<float>::max()};  // 이 원 안에 머문다. 기본값은 경계 없음
    std::vector<Circle> obstacles;                                       // 이 원들 안에 들어가지 않는다
};

// 반지름 bodyRadius 인 몸이 position 에 있을 때, 겹친 만큼 막는 면의 바깥 방향(노멀)으로 밀어낸 위치.
// 움직인 뒤에 부르면 막는 방향 성분만 없어지므로 벽·장애물 표면을 따라 미끄러진다.
// 장애물과 벽이 서로 다시 밀어 넣지 않도록 자리를 찾을 때까지 몇 번 반복하고, 벽은 항상 지킨다.
// 주의: 한 번에 몸 반지름보다 많이 움직이면 얇은 장애물을 건너뛸 수 있으니 나눠서 움직이며 부른다.
glm::vec2 pushOut(const glm::vec2& position, float bodyRadius, const CircleColliders& colliders);
