#version 410 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uViewProjection;
uniform mat3 uNormalMatrix;

out vec3 vPositionWorld;
out vec3 vNormalWorld;

void main()
{
    vec4 positionWorld = uModel * vec4(aPosition, 1.0);
    vPositionWorld = positionWorld.xyz;
    vNormalWorld = uNormalMatrix * aNormal;
    gl_Position = uViewProjection * positionWorld;
}
