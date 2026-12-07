#version 410 core

// 그림자 맵: 광원 시점에서 깊이만 그린다 (색은 쓰지 않는다).

layout(location = 0) in vec3 aPosition;

uniform mat4 uModel;
uniform mat4 uLightViewProjection;

void main()
{
    gl_Position = uLightViewProjection * uModel * vec4(aPosition, 1.0);
}
