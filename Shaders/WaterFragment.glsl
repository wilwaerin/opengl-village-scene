#version 400

uniform sampler2D skyTex;
uniform sampler2D waterDepthTex;

uniform float waterTime;
uniform float seaLevel;
uniform vec3 cameraPosition;
uniform vec3 directionToLight;

uniform vec2 terrainOrigin;
uniform vec2 terrainSize;

in vec3 worldPosition;

out vec4 fragColour;

const float PI = 3.14159265;

vec2 PanoramaUV(vec3 direction) {
    direction = normalize(direction);

    return vec2(
        atan(direction.z, direction.x) / (2.0 * PI) + 0.5,
        acos(clamp(direction.y, -1.0, 1.0)) / PI
    );
}

float WaveHeight(vec2 p) {
    float t = waterTime;

    vec2 warped = p + vec2(
        sin(p.y * 0.13 + t * 0.18),
        cos(p.x * 0.11 - t * 0.15)
    ) * 1.4;

    return
        sin(dot(warped, vec2(0.31, 0.17)) + t * 0.65) * 0.065 +
        sin(dot(warped, vec2(-0.23, 0.41)) - t * 0.48) * 0.045 +
        sin(dot(warped, vec2(0.67, -0.38)) + t * 0.91) * 0.018;
}

float BaseWaterDepth(vec2 p) {
    vec2 uv = (p - terrainOrigin) / terrainSize;
    vec2 edgeUV = clamp(uv, vec2(0.0), vec2(1.0));
    vec2 packedDepth = textureLod(waterDepthTex, edgeUV, 0.0).rg;
    float encoded = dot(packedDepth, vec2(256.0, 1.0)) / 257.0;
    float depth = mix(-4.0, 8.0, encoded);
    float outsideDistance = length((uv - edgeUV) * terrainSize);
    return mix(depth, 8.0, smoothstep(0.0, 40.0, outsideDistance));
}

float FoamHash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float FoamNoise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    vec2 blend = f * f * (3.0 - 2.0 * f);

    float a = FoamHash(cell);
    float b = FoamHash(cell + vec2(1.0, 0.0));
    float c = FoamHash(cell + vec2(0.0, 1.0));
    float d = FoamHash(cell + vec2(1.0, 1.0));

    return mix(
        mix(a, b, blend.x),
        mix(c, d, blend.x),
        blend.y
    );
}

float FoamDetail(vec2 p) {
    return FoamNoise(p) * 0.57
         + FoamNoise(p * 2.03 + vec2(17.2, 9.4)) * 0.29
         + FoamNoise(p * 4.11 + vec2(5.7, 23.1)) * 0.14;
}

vec3 CalculateWaveNormal(vec2 p) {
    const float stepSize = 0.2;

    float slopeX = (
        WaveHeight(p + vec2(stepSize, 0.0)) -
        WaveHeight(p - vec2(stepSize, 0.0))
    ) / (2.0 * stepSize);

    float slopeZ = (
        WaveHeight(p + vec2(0.0, stepSize)) -
        WaveHeight(p - vec2(0.0, stepSize))
    ) / (2.0 * stepSize);

    return normalize(vec3(-slopeX, 1.0, -slopeZ));

}

float CalculateFoam(vec2 p, float depth, float cameraDistance) {
    float coastVariation = FoamNoise(p * 0.16 + vec2(8.3, 21.7));

    float foamWidth = mix(0.35, 0.85, coastVariation);

    vec2 drift = vec2(0.0);

    vec2 distortion = vec2(
        FoamNoise(p * 0.25 + drift),
        FoamNoise(p * 0.25 - drift + vec2(31.4, 7.8))
    ) - vec2(0.5);

    float patches = FoamDetail(
        p * 0.85 + distortion * 1.8 + drift
    );

    float brokenDepth = depth + (patches - 0.5) * 0.18;

    float shoreMask = 1.0 - smoothstep(
        0.03,
        foamWidth,
        brokenDepth
    );

    float coverage = smoothstep(0.32, 0.67, patches);

    float foam = shoreMask * coverage;

    foam *= 1.0 - smoothstep(100.0, 220.0, cameraDistance);
    return clamp(foam * 0.90, 0.0, 1.0);
}

vec3 ApplyFog(vec3 colour, vec3 cameraToSurface, float cameraDistance) {
    float fogAmount = smoothstep(
        150.0,
        280.0,
        cameraDistance
    );

    vec2 skyUV = PanoramaUV(cameraToSurface);
    vec2 hazeUV = vec2(skyUV.x, min(skyUV.y, 0.48));

    vec3 horizonColour = texture(skyTex, hazeUV).rgb;
    vec3 backgroundColour = texture(skyTex, skyUV).rgb;

    float backgroundMatch = smoothstep(
        230.0,
        280.0,
        cameraDistance
    );

    vec3 fogColour = mix(
        horizonColour,
        backgroundColour,
        backgroundMatch
    );

    return mix(colour, fogColour, fogAmount);
}

void main() {
    vec2 p = worldPosition.xz;

    vec3 geometricNormal = normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));
    if (geometricNormal.y < 0.0) geometricNormal = -geometricNormal;
    vec3 rippleNormal = CalculateWaveNormal(p);
    vec3 normal = normalize(geometricNormal + rippleNormal - vec3(0.0, 1.0, 0.0));
    vec3 toCamera = cameraPosition - worldPosition;
    float cameraDistance = length(toCamera);

    vec3 viewDirection =
        toCamera / max(cameraDistance, 0.0001);

    vec3 lightDirection = normalize(directionToLight);

    float depth = BaseWaterDepth(p) + worldPosition.y - seaLevel;

    vec3 shallowColour = vec3(0.16, 0.43, 0.45);
    vec3 deepColour = vec3(0.055, 0.27, 0.34);

    vec3 waterColour = mix(
        shallowColour,
        deepColour,
        smoothstep(0.0, 2.0, depth)
    );

    float diffuse = max(dot(normal, lightDirection), 0.0);
    waterColour *= 0.85 + 0.15 * diffuse;

    vec3 reflectionDirection =
        reflect(-viewDirection, normal);

    vec3 skyReflection =
        texture(skyTex, PanoramaUV(reflectionDirection)).rgb;

    float facing =
        clamp(dot(normal, viewDirection), 0.0, 1.0);

    float fresnel =
        0.02 + 0.98 * pow(1.0 - facing, 5.0);

    vec3 colour = mix(
        waterColour,
        skyReflection,
        fresnel
    );

    vec3 reflectedLight = reflect(-lightDirection, normal);

    float sunHighlight = pow(
        max(dot(reflectedLight, viewDirection), 0.0),
        96.0
    );

    colour += vec3(1.0, 0.88, 0.68) * sunHighlight * 0.30;

    float foam = CalculateFoam(p, depth, cameraDistance);
    colour = mix(colour, vec3(0.88, 0.93, 0.90), foam);

    fragColour = vec4(ApplyFog(colour, -viewDirection, cameraDistance), 1.0);
}
