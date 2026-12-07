#version 410 core

// PBR(metallic-roughness) 셰이딩.
//   직접광  : Cook-Torrance BRDF = D(GGX) · F(Schlick) · G(Smith) / (4 (N·V)(N·L)) + 램버트 확산
//             방향광 하나 + 위치가 있는 광원(점광원·스포트라이트) 여러 개. 모두 같은 BRDF 로 계산한다
//   앰비언트: 반구(하늘·바닥) 조명. 확산은 노멀 방향, 반사는 반사 방향의 색을 쓴다
//             스포트라이트가 비추는 곳은 아래(바닥·받침대)에서 튀어 오르는 빛만큼 바닥 색을 밝힌다
//   그림자  : 그림자 맵이 있는 스포트라이트는 광원 시점 깊이와 비교해 가려진 만큼 그 빛을 뺀다 (PCF 3×3)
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

// 위치가 있는 광원. 원뿔이 180° 면(cosOuter = -1) 점광원, 그보다 좁으면 스포트라이트다.
struct LocalLight {
    vec3 positionWorld;
    vec3 directionWorld;  // 스포트라이트가 비추는 방향 (정규화됨)
    vec3 color;           // 세기를 곱한 색. 1 m 거리에서 빛에 수직인 흰 면이 이만큼 밝아진다
    float rangeMeters;    // 이 거리에서 빛이 0 이 된다
    float cosInner;       // 원뿔 안쪽 반각의 cos. 이 안은 최대 밝기
    float cosOuter;       // 원뿔 바깥쪽 반각의 cos. 이 밖은 0
    float sourceRadius;   // 광원 자체의 반지름(m). 클수록 금속에 비치는 하이라이트가 넓고 흐려진다
    int shadowIndex;      // uShadows · uShadowMaps 의 장 번호. -1 이면 그림자가 없다
};
const int kMaxLocalLights = 32;  // Lighting.h 의 kMaxLocalLights 와 같아야 한다
uniform LocalLight uLocalLights[kMaxLocalLights];
uniform int uLocalLightCount;

// 그림자 맵 한 장의 정보
struct ShadowCaster {
    mat4 viewProjection;  // 월드 → 광원 클립 공간 (그림자 맵을 그릴 때 쓴 것과 같다)
    float texelAngle;     // 텍셀 하나가 광원에서 1 m 떨어진 곳에서 덮는 길이. 거리를 곱하면 텍셀 크기(m)
};
const int kMaxShadowCasters = 12;  // Lighting.h 의 kMaxShadowCasters 와 같아야 한다
uniform ShadowCaster uShadows[kMaxShadowCasters];
uniform sampler2DArrayShadow uShadowMaps;  // 비교 모드라 읽으면 깊이 대신 가시성(0 ~ 1)이 나온다

uniform vec3 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;
uniform float uOpacity;
// X-ray 정도(0 ~ 1). 정면은 투명하게, 윤곽은 진하게 남겨 외피의 모양이 보이게 한다 (프레넬).
uniform float uXray;

uniform sampler2D uBaseColorMap;     // sRGB 텍스처라 읽으면 선형 색이 나온다
uniform int uHasBaseColorMap;        // 0 이면 텍스처를 쓰지 않는다
uniform float uBaseColorMapStrength;
uniform float uBaseColorMapMeters;

out vec4 outColor;

const float kPi = 3.14159265;
const float kGamma = 2.2;
const float kMinRoughness = 0.045;  // 0 이면 하이라이트가 한 점으로 줄어 깜빡인다
const float kMinDot = 1e-4;         // 0 으로 나누기 방지
const float kMinDistance2 = 0.01;   // 광원에 아주 가까운 곳(10 cm 안)에서 밝기가 무한히 커지지 않게 한다
// 스포트라이트를 받은 바닥·받침대 윗면이 위로 되튀기는 빛의 비율 (나무·바닥의 대략적인 반사율, 선형).
// 금속은 퍼지는 빛이 없어 스포트라이트를 직접 받는 곳은 작은 하이라이트로만 보인다. 실제로는 아래의 밝게 비친
// 받침대가 금속 표면에 비쳐 전시물 전체가 밝아 보이므로, 그 반사를 앰비언트의 바닥 색으로 흉내 낸다.
const float kLocalBounceAlbedo = 0.2;
// 그림자 맵을 읽을 위치를 노멀 방향으로 텍셀 몇 개만큼 띄운다. 표면이 자기 그림자에 가려 줄무늬가 생기는 것을 막는다.
// 너무 크면 그림자가 물체에서 떨어져 보인다 (피터 패닝).
const float kShadowNormalOffsetTexels = 1.5;
const vec3 kDielectricF0 = vec3(0.04);  // 비금속은 정면에서 약 4% 만 반사한다
const float kSharpestHorizon = 0.03;    // 매끈한 금속에 비치는 지평선의 번짐 폭
const float kTriplanarSharpness = 4.0;  // 클수록 세 투영 방향이 섞이는 경계가 좁다
const float kGrainRoughness = 0.25;     // 텍스처의 어두운 줄(나뭇결)에 더하는 거칠기
const float kGrainDarkLuminance = 0.06; // 이보다 어두운 텍스처 부분을 나뭇결 줄로 본다 (선형 밝기, 나무 텍스처 하위 30% 정도)
const float kXrayFaceOpacity = 0.12;
const float kXrayRimOpacity = 0.85;
const float kXrayRimPower = 3.0;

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
// l 방향(표면 → 광원)에서 오는 빛 하나가 v 방향으로 반사되는 양.
// irradiance 는 "빛에 수직인 흰 면이 이만큼 밝아진다" 는 단위라서 π 를 곱한다 (Lighting.h).
// sourceAlpha: 광원 크기만큼 하이라이트 퍼짐(GGX alpha)을 넓히는 양. 점광원·방향광은 0.
//   크기가 있는 광원(면광원)은 금속에 점이 아니라 넓은 면으로 비친다. GGX 분포는 alpha 가 바뀌어도 적분이 1 이라
//   넓힌 만큼 최고 밝기가 낮아져 에너지는 그대로다.
vec3 shadeLight(vec3 n, vec3 v, float nDotV, vec3 l, vec3 irradiance, vec3 albedo, float roughness, vec3 f0,
                float sourceAlpha)
{
    float nDotL = dot(n, l);
    if (nDotL <= 0.0) {
        return vec3(0.0);
    }
    vec3 h = normalize(l + v);
    float nDotH = max(dot(n, h), 0.0);
    float hDotV = max(dot(h, v), 0.0);

    float d = distributionGgx(nDotH, min(roughness * roughness + sourceAlpha, 1.0));
    float g = geometrySmith(nDotV, nDotL, roughness);
    vec3 f = fresnelSchlick(hDotV, f0);
    vec3 specular = d * g * f / (4.0 * nDotV * max(nDotL, kMinDot));

    // 반사되지 않은 빛만 확산되고(에너지 보존), 금속은 확산이 없다.
    vec3 kd = (1.0 - f) * (1.0 - uMetallic);
    vec3 diffuse = kd * albedo / kPi;

    return (diffuse + specular) * irradiance * kPi * nDotL;
}

vec3 directLight(vec3 n, vec3 v, float nDotV, vec3 albedo, float roughness, vec3 f0)
{
    return shadeLight(n, v, nDotV, normalize(-uLightDirectionWorld), uLightColor, albedo, roughness, f0, 0.0);
}

// 거리 감쇠: 역제곱(1/d²)에, 영향 거리에서 0 이 되도록 (1 - (d/r)⁴)² 를 곱해 부드럽게 끊는다.
float distanceFalloff(float lightDistance, float rangeMeters)
{
    float ratio = lightDistance / rangeMeters;
    float window = clamp(1.0 - ratio * ratio * ratio * ratio, 0.0, 1.0);
    return window * window / max(lightDistance * lightDistance, kMinDistance2);
}

// 스포트라이트 원뿔: 안쪽 각 안은 1, 바깥쪽 각 밖은 0, 그 사이는 smoothstep 으로 부드럽게 줄인다.
float coneFalloff(vec3 toSurface, vec3 spotDirection, float cosInner, float cosOuter)
{
    float t = clamp((dot(toSurface, spotDirection) - cosOuter) / max(cosInner - cosOuter, kMinDot), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// bounceIrradiance: 이 위치에 빛을 향한 면이 받는 위치 광원의 빛 합 (노멀과 무관). 되튀는 빛 계산에 쓴다.
// 그림자 맵에서 본 가시성: 1 = 광원이 다 보임, 0 = 다 가려짐. 주변 3×3 텍셀을 비교해 평균을 내 경계를 흐린다 (PCF).
// 텍스처의 선형 필터가 텍셀마다 이웃 4 개를 한 번 더 섞어 준다.
float shadowVisibility(int shadowIndex, vec3 position, vec3 n, float lightDistance)
{
    float texelMeters = lightDistance * uShadows[shadowIndex].texelAngle;
    vec3 offsetPosition = position + n * texelMeters * kShadowNormalOffsetTexels;
    vec4 clip = uShadows[shadowIndex].viewProjection * vec4(offsetPosition, 1.0);
    if (clip.w <= 0.0) {
        return 1.0;
    }
    vec3 coord = clip.xyz / clip.w * 0.5 + 0.5;
    if (coord.z >= 1.0) {
        return 1.0;  // 그림자 맵의 깊이 범위 밖
    }
    vec2 texel = 1.0 / vec2(textureSize(uShadowMaps, 0).xy);
    float visible = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 uv = coord.xy + vec2(float(x), float(y)) * texel;
            visible += texture(uShadowMaps, vec4(uv, float(shadowIndex), coord.z));
        }
    }
    return visible / 9.0;
}

vec3 localLights(vec3 position, vec3 n, vec3 v, float nDotV, vec3 albedo, float roughness, vec3 f0,
                 out vec3 bounceIrradiance)
{
    vec3 color = vec3(0.0);
    bounceIrradiance = vec3(0.0);
    for (int i = 0; i < uLocalLightCount; ++i) {
        vec3 toLight = uLocalLights[i].positionWorld - position;
        float lightDistance = length(toLight);
        if (lightDistance >= uLocalLights[i].rangeMeters) {
            continue;
        }
        vec3 l = toLight / max(lightDistance, kMinDot);
        float falloff = distanceFalloff(lightDistance, uLocalLights[i].rangeMeters) *
                        coneFalloff(-l, uLocalLights[i].directionWorld, uLocalLights[i].cosInner,
                                    uLocalLights[i].cosOuter);
        if (falloff > 0.0) {
            vec3 irradiance = uLocalLights[i].color * falloff;
            // 되튀는 빛은 아래 받침대·바닥에서 오므로, 이 점이 그림자 속이어도 줄이지 않는다
            bounceIrradiance += irradiance;
            if (uLocalLights[i].shadowIndex >= 0) {
                irradiance *= shadowVisibility(uLocalLights[i].shadowIndex, position, n, lightDistance);
            }
            // 광원이 보이는 크기(반지름 / 거리)만큼 하이라이트를 넓힌다
            float sourceAlpha = uLocalLights[i].sourceRadius / (2.0 * max(lightDistance, kMinDot));
            color += shadeLight(n, v, nDotV, l, irradiance, albedo, roughness, f0, sourceAlpha);
        }
    }
    return color;
}

// direction 쪽에서 오는 하늘·바닥 빛. blur 가 작을수록 지평선이 또렷하다.
vec3 hemisphere(vec3 direction, float blur, vec3 groundColor)
{
    return mix(groundColor, uAmbientSkyColor, smoothstep(-blur, blur, direction.y));
}

vec3 ambientLight(vec3 n, vec3 v, float nDotV, vec3 albedo, float roughness, vec3 f0, vec3 bounceIrradiance)
{
    vec3 groundColor = uAmbientGroundColor + bounceIrradiance * kLocalBounceAlbedo;
    vec3 f = fresnelSchlickRoughness(nDotV, f0, roughness);
    vec3 kd = (1.0 - f) * (1.0 - uMetallic);
    vec3 diffuse = kd * albedo * hemisphere(n, 1.0, groundColor);

    // 반사 방향의 하늘·바닥이 비친다. 거칠수록 반사 방향을 노멀 쪽으로 기울이고 지평선을 번지게 한다.
    vec3 r = reflect(-v, n);
    vec3 blurred = normalize(mix(r, n, roughness * roughness));
    vec3 specular = f * hemisphere(blurred, mix(kSharpestHorizon, 1.0, roughness), groundColor);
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

    vec3 bounceIrradiance;
    vec3 color = directLight(n, v, nDotV, albedo, roughness, f0) +
                 localLights(vPositionWorld, n, v, nDotV, albedo, roughness, f0, bounceIrradiance) +
                 ambientLight(n, v, nDotV, albedo, roughness, f0, bounceIrradiance);

    color = toneMapAces(color * uExposure);
    float rim = pow(clamp(1.0 - nDotV, 0.0, 1.0), kXrayRimPower);
    float opacity = uOpacity * mix(1.0, mix(kXrayFaceOpacity, kXrayRimOpacity, rim), uXray);
    outColor = vec4(pow(color, vec3(1.0 / kGamma)), opacity);
}
