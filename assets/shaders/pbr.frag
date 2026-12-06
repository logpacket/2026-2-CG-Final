#version 410 core

// PBR(metallic-roughness) 셰이딩.
//   직접광  : Cook-Torrance BRDF = D(GGX) · F(Schlick) · G(Smith) / (4 (N·V)(N·L)) + 램버트 확산
//   앰비언트: 반구(하늘·바닥) 조명. 확산은 노멀 방향, 반사는 반사 방향의 색을 쓴다
//   텍스처  : (있으면) 색 텍스처를 물체 공간에서 트라이플래너로 투영해 baseColor 와 섞는다
//   출력    : 노출 → ACES 톤 매핑 → 감마 2.2
// 입력 색(uBaseColor, 조명 색)은 모두 선형 공간이다. sRGB → 선형 변환은 렌더러가 한다.

in vec3 vPositionWorld;
in vec3 vNormalWorld;
in vec3 vPositionObject;
in vec3 vNormalObject;

uniform vec3 uCameraPositionWorld;
uniform vec3 uLightDirectionWorld;  // 빛이 나아가는 방향
uniform vec3 uLightColor;           // 세기를 곱한 색
uniform vec3 uAmbientSkyColor;
uniform vec3 uAmbientGroundColor;
uniform float uExposure;

uniform vec3 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;

uniform sampler2D uBaseColorMap;     // sRGB 텍스처라 읽으면 선형 색이 나온다
uniform int uHasBaseColorMap;        // 0 이면 텍스처를 쓰지 않는다
uniform float uBaseColorMapStrength;
uniform float uBaseColorMapMeters;

out vec4 outColor;

const float kPi = 3.14159265;
const float kGamma = 2.2;
const float kMinRoughness = 0.045;  // 0 이면 하이라이트가 한 점으로 줄어 깜빡인다
const float kMinDot = 1e-4;         // 0 으로 나누기 방지
const vec3 kDielectricF0 = vec3(0.04);  // 비금속은 정면에서 약 4% 만 반사한다
const float kSharpestHorizon = 0.03;    // 매끈한 금속에 비치는 지평선의 번짐 폭
const float kTriplanarSharpness = 4.0;  // 클수록 세 투영 방향이 섞이는 경계가 좁다
const float kGrainRoughness = 0.25;     // 텍스처의 어두운 줄(나뭇결)에 더하는 거칠기
const float kGrainDarkLuminance = 0.06; // 이보다 어두운 텍스처 부분을 나뭇결 줄로 본다 (선형 밝기, 나무 텍스처 하위 30% 정도)

// ---------------------------------------------------------------- 텍스처

// 트라이플래너 투영: 물체 공간에서 x·y·z 세 방향으로 텍스처를 비추고, 면이 향한 방향의 비율만큼 섞는다.
// 옆면(x, z 방향)은 텍스처의 가로(u)를 위아래(y)에 맞춰 나뭇결이 세로로 흐르게 한다.
vec3 sampleTriplanar(vec3 position, vec3 normal)
{
    vec3 weights = pow(abs(normal), vec3(kTriplanarSharpness));
    weights /= max(weights.x + weights.y + weights.z, kMinDot);
    // + 0.5: 물체 원점을 텍스처 한 장의 가운데에 둔다. 거울 반복의 이음매가 물체 한가운데를 지나지 않게 한다.
    vec3 p = position / uBaseColorMapMeters + 0.5;
    vec3 alongX = texture(uBaseColorMap, p.yz).rgb;
    vec3 alongY = texture(uBaseColorMap, p.xz).rgb;
    vec3 alongZ = texture(uBaseColorMap, p.yx).rgb;
    return alongX * weights.x + alongY * weights.y + alongZ * weights.z;
}

// ---------------------------------------------------------------- BRDF

// D: 하프웨이 벡터 방향을 향한 미세면의 비율 (GGX / Trowbridge-Reitz). alpha = roughness²
float distributionGgx(float nDotH, float alpha)
{
    float alpha2 = alpha * alpha;
    float d = nDotH * nDotH * (alpha2 - 1.0) + 1.0;
    return alpha2 / (kPi * d * d);
}

// G: 미세면끼리 서로 가려 줄어드는 빛 (Smith + Schlick-GGX, 직접광용 k = (r + 1)² / 8)
float geometrySmith(float nDotV, float nDotL, float roughness)
{
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    float viewTerm = nDotV / (nDotV * (1.0 - k) + k);
    float lightTerm = nDotL / (nDotL * (1.0 - k) + k);
    return viewTerm * lightTerm;
}

// F: 보는 각도에 따른 반사율 (Schlick 근사). f0 = 정면에서 본 반사율
vec3 fresnelSchlick(float cosTheta, vec3 f0)
{
    return f0 + (1.0 - f0) * pow(1.0 - cosTheta, 5.0);
}

// 앰비언트용 F: 거친 표면은 비스듬히 봐도 반사가 덜 강해진다 (Lagarde 의 근사)
vec3 fresnelSchlickRoughness(float cosTheta, vec3 f0, float roughness)
{
    return f0 + (max(vec3(1.0 - roughness), f0) - f0) * pow(1.0 - cosTheta, 5.0);
}

// ---------------------------------------------------------------- 조명

// 방향광 하나의 기여. 그림자가 생기면 반환값에 가시성(0 ~ 1)을 곱한다.
vec3 directLight(vec3 n, vec3 v, float nDotV, vec3 albedo, float roughness, vec3 f0)
{
    vec3 l = normalize(-uLightDirectionWorld);
    float nDotL = dot(n, l);
    if (nDotL <= 0.0) {
        return vec3(0.0);
    }
    vec3 h = normalize(l + v);
    float nDotH = max(dot(n, h), 0.0);
    float hDotV = max(dot(h, v), 0.0);

    float d = distributionGgx(nDotH, roughness * roughness);
    float g = geometrySmith(nDotV, nDotL, roughness);
    vec3 f = fresnelSchlick(hDotV, f0);
    vec3 specular = d * g * f / (4.0 * nDotV * max(nDotL, kMinDot));

    // 반사되지 않은 빛만 확산되고(에너지 보존), 금속은 확산이 없다.
    vec3 kd = (1.0 - f) * (1.0 - uMetallic);
    vec3 diffuse = kd * albedo / kPi;

    // uLightColor 는 "빛에 수직인 흰 면이 이만큼 밝아진다" 는 단위라서 π 를 곱한다 (Lighting.h).
    return (diffuse + specular) * uLightColor * kPi * nDotL;
}

// direction 쪽에서 오는 하늘·바닥 빛. blur 가 작을수록 지평선이 또렷하다.
vec3 hemisphere(vec3 direction, float blur)
{
    return mix(uAmbientGroundColor, uAmbientSkyColor, smoothstep(-blur, blur, direction.y));
}

vec3 ambientLight(vec3 n, vec3 v, float nDotV, vec3 albedo, float roughness, vec3 f0)
{
    vec3 f = fresnelSchlickRoughness(nDotV, f0, roughness);
    vec3 kd = (1.0 - f) * (1.0 - uMetallic);
    vec3 diffuse = kd * albedo * hemisphere(n, 1.0);

    // 반사 방향의 하늘·바닥이 비친다. 거칠수록 반사 방향을 노멀 쪽으로 기울이고 지평선을 번지게 한다.
    vec3 r = reflect(-v, n);
    vec3 blurred = normalize(mix(r, n, roughness * roughness));
    vec3 specular = f * hemisphere(blurred, mix(kSharpestHorizon, 1.0, roughness));
    return diffuse + specular;
}

vec3 toneMapAces(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 n = normalize(vNormalWorld);
    vec3 v = normalize(uCameraPositionWorld - vPositionWorld);
    float nDotV = max(dot(n, v), kMinDot);

    float roughness = uRoughness;
    vec3 albedo = uBaseColor;
    if (uHasBaseColorMap != 0) {
        vec3 mapColor = sampleTriplanar(vPositionObject, normalize(vNormalObject));
        albedo = mix(uBaseColor, mapColor, uBaseColorMapStrength);
        // 나뭇결의 어두운 줄은 조금 더 거칠게 해서 결 사이로 광택이 갈라져 보이게 한다.
        float luminance = dot(mapColor, vec3(0.2126, 0.7152, 0.0722));
        float grain = 1.0 - smoothstep(0.0, kGrainDarkLuminance, luminance);
        roughness += kGrainRoughness * grain * uBaseColorMapStrength;
    }
    roughness = clamp(roughness, kMinRoughness, 1.0);

    vec3 f0 = mix(kDielectricF0, albedo, uMetallic);

    vec3 color = directLight(n, v, nDotV, albedo, roughness, f0) + ambientLight(n, v, nDotV, albedo, roughness, f0);

    color = toneMapAces(color * uExposure);
    outColor = vec4(pow(color, vec3(1.0 / kGamma)), 1.0);
}
