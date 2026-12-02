#version 410 core

in vec3 vPositionWorld;
in vec3 vNormalWorld;

uniform vec3 uCameraPositionWorld;
uniform vec3 uLightDirectionWorld;
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;
uniform vec3 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;

out vec4 outColor;

const float kGamma = 2.2;
const float kMinRoughness = 0.05;
const vec3 kDielectricSpecular = vec3(0.04);

float shininessFromRoughness(float roughness)
{
    float r = max(roughness, kMinRoughness);
    return max(2.0 / (r * r * r * r) - 2.0, 1.0);
}

void main()
{
    vec3 normal = normalize(vNormalWorld);
    vec3 toLight = normalize(-uLightDirectionWorld);
    vec3 toCamera = normalize(uCameraPositionWorld - vPositionWorld);
    vec3 halfway = normalize(toLight + toCamera);

    float diffuse = max(dot(normal, toLight), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0) {
        specular = pow(max(dot(normal, halfway), 0.0), shininessFromRoughness(uRoughness));
    }

    vec3 diffuseColor = uBaseColor * (1.0 - uMetallic);
    vec3 specularColor = mix(kDielectricSpecular, uBaseColor, uMetallic);
    vec3 color = uAmbientColor * uBaseColor + uLightColor * (diffuseColor * diffuse + specularColor * specular);

    outColor = vec4(pow(color, vec3(1.0 / kGamma)), 1.0);
}
