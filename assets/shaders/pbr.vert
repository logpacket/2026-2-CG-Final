#version 410 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uViewProjection;
uniform mat3 uNormalMatrix;

out vec3 vPositionWorld;
out vec3 vNormalWorld;
// 절차적 노이즈는 물체 공간 위치로 계산한다. 부품을 옮겨도 무늬가 표면에 붙어 따라간다.
out vec3 vPositionObject;

void main()
{
    vec4 positionWorld = uModel * vec4(aPosition, 1.0);
    vPositionWorld = positionWorld.xyz;
    vNormalWorld = uNormalMatrix * aNormal;
    vPositionObject = aPosition;
    gl_Position = uViewProjection * positionWorld;
}
