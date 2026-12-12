#version 400

uniform sampler2D diffuseTex;
uniform sampler2D sandTex;
uniform sampler2D fogSkyTex;
uniform sampler2D dryGroundTex;
uniform sampler2D gardenGroundTex;
uniform sampler2D gravelTex;
uniform sampler2D farmSoilTex;

uniform bool useSolidColour;
uniform bool useTerrainBlend;
uniform vec4 solidColour;

uniform bool useLampLight;
uniform vec3 lampLightPosition;
uniform vec3 lampLightDirection;

uniform vec2 lampSettings;

uniform vec2 lampConeCos;

uniform vec3 materialEmission;

uniform sampler2D shadowTex;
uniform mat4 lightViewProjection;

uniform bool shadowPass;

uniform bool useAlphaMask;
uniform float alphaCutoff;

uniform vec3 directionToLight;

in Vertex {
    vec2 texCoord;
    vec3 normal;
    float worldHeight;
    vec2 worldXZ;
    vec3 viewDirection;
} IN;

out vec4 fragColour;

float SoilHash(vec2 p) {
    return fract(
        sin(dot(p, vec2(127.1, 311.7))) * 43758.5453
    );
}

float SoilNoise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);

    return mix(
        mix(
            SoilHash(cell),
            SoilHash(cell + vec2(1, 0)),
            u.x
        ),
        mix(
            SoilHash(cell + vec2(0, 1)),
            SoilHash(cell + vec2(1, 1)),
            u.x
        ),
        u.y
    );
}

float GroundArea(vec2 p, vec2 centre, vec2 halfSize) {
    vec2 q = abs(p - centre) - halfSize;
    float distanceToEdge = max(q.x, q.y);

    return 1.0 - smoothstep(-1.0, 1.0, distanceToEdge);
}

vec4 GetSurfaceColour() {
    if (useSolidColour) {
        return solidColour;
    }

    if (!useTerrainBlend) {
        return texture(diffuseTex, IN.texCoord);
    }

    vec2 p = IN.worldXZ;

    vec2 uv = p / 6.0;
    float variation = SoilNoise(p * 0.085);

    vec3 dirt = texture(diffuseTex, uv).rgb;
    vec3 dry = texture(dryGroundTex, uv * 0.83).rgb;
    vec3 garden = texture(gardenGroundTex, uv).rgb;
    vec3 gravel = texture(gravelTex, uv * 1.2).rgb;
    vec3 farm = texture(farmSoilTex, uv).rgb;

    vec3 colour = mix(
        dirt,
        dry,
        smoothstep(0.2, 0.8, variation) * 0.65
    );

    float gardenArea = GroundArea(
        p, vec2(-31, 31), vec2(23, 23)
    );

    colour = mix(
        colour,
        mix(dirt, garden, 0.75),
        gardenArea
    );

    float courtyard = GroundArea(
        p, vec2(-26, 27), vec2(9, 7)
    );

    float driveway = GroundArea(
        p, vec2(-22.5, 14), vec2(2, 10)
    );

    colour = mix(
        colour,
        gravel,
        max(courtyard, driveway) * gardenArea
    );

    vec2 fieldPosition =
        p + vec2(SoilNoise(p * 0.3) - 0.5) * 0.7;

    float fieldA = GroundArea(
        fieldPosition, vec2(20, 24), vec2(9, 13)
    );

    float fieldB = GroundArea(
        fieldPosition, vec2(40, 24), vec2(8, 13)
    );

    float fieldMask = max(fieldA, fieldB);

    float rows =
        0.5 + 0.5 * cos(p.x * 6.2831853 / 1.4);

    farm *= mix(0.90, 1.04, rows);
    colour = mix(colour, farm, fieldMask);

    float inland = smoothstep(1.5, 2.8, IN.worldHeight);

    vec2 offset = max(
        abs(p) - vec2(44.0),
        vec2(0.0)
    );

    float beach = smoothstep(
        -0.6,
        0.8,
        length(offset) - 18.0
    );

    inland *= 1.0 - beach;

    vec3 sand = texture(sandTex, IN.texCoord).rgb;

    return vec4(
        mix(sand, colour, inland),
        1.0
    );
}

float GetSunVisibility(vec3 surfaceNormal) {
    vec3 worldPosition = vec3(
        IN.worldXZ.x,
        IN.worldHeight,
        IN.worldXZ.y
    );

    vec4 lightPosition =
        lightViewProjection * vec4(worldPosition, 1.0);

    vec3 projected =
        lightPosition.xyz / lightPosition.w;

    projected = projected * 0.5 + 0.5;

    if (projected.x <= 0.0 || projected.x >= 1.0 ||
        projected.y <= 0.0 || projected.y >= 1.0 ||
        projected.z <= 0.0 || projected.z >= 1.0) {
        return 1.0;
    }

    float nDotL = max(
        dot(
            normalize(surfaceNormal),
            normalize(directionToLight)
        ),
        0.0
    );

    float bias = max(
        0.0002 * (1.0 - nDotL),
        0.00005
    );

    vec2 texel =
        1.0 / vec2(textureSize(shadowTex, 0));

    float visibility = 0.0;

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float depth = texture(
                shadowTex,
                projected.xy + vec2(x, y) * texel
            ).r;

            visibility +=
                projected.z - bias <= depth ? 1.0 : 0.0;
        }
    }

    return visibility / 9.0;
}

vec3 ApplyLighting(vec3 surfaceColour, vec3 surfaceNormal) {
    vec3 normalDirection = normalize(surfaceNormal);
    vec3 lightDirection = normalize(directionToLight);

    float diffuse = max(
        dot(normalDirection, lightDirection),
        0.0
    );

    float upwardFacing = normalDirection.y * 0.5 + 0.5;

    vec3 ambientLight = mix(
        vec3(0.30, 0.29, 0.27),
        vec3(0.55, 0.60, 0.68),
        upwardFacing
    );

    vec3 sunColour = vec3(1.0, 0.88, 0.68);

    float sunVisibility = GetSunVisibility(surfaceNormal);

    vec3 sunlight =
    sunColour * diffuse * 0.85 * sunVisibility;

    vec3 litColour =
        surfaceColour * (ambientLight + sunlight);

    return litColour;
}

vec3 ApplyLampLighting(
    vec3 surfaceColour,
    vec3 surfaceNormal) {

    if (!useLampLight) {
        return vec3(0.0);
    }

    vec3 worldPosition = vec3(
        IN.worldXZ.x,
        IN.worldHeight,
        IN.worldXZ.y
    );

    vec3 toLight = lampLightPosition - worldPosition;
    float distanceToLight = length(toLight);

    vec3 L = toLight / max(distanceToLight, 0.0001);

    float angleCos = dot(
        -L,
        normalize(lampLightDirection)
    );

    float cone = smoothstep(
        lampConeCos.y,
        lampConeCos.x,
        angleCos
    );

    float rangeFade = 1.0 - smoothstep(
        lampSettings.y * 0.75,
        lampSettings.y,
        distanceToLight
    );

    float attenuation = rangeFade / (
        1.0 +
        0.14 * distanceToLight +
        0.10 * distanceToLight * distanceToLight
    );

    float diffuse = max(
        dot(normalize(surfaceNormal), L),
        0.0
    );

    vec3 warmColour = vec3(1.0, 0.76, 0.48);

    return surfaceColour *
        warmColour *
        lampSettings.x *
        diffuse *
        cone *
        attenuation;
}

vec3 ApplyFog(vec3 litColour, vec3 cameraToSurface) {

    float cameraDistance = length(cameraToSurface);

    const float fogStart = 150.0;
    const float fogEnd = 280.0;

    float fogAmount = smoothstep(
        fogStart,
        fogEnd,
        cameraDistance
    );

    vec3 direction =
        cameraToSurface / max(cameraDistance, 0.0001);

    const float PI = 3.14159265;

    vec2 skyUV = vec2(
        atan(direction.z, direction.x) / (2.0 * PI) + 0.5,
        acos(clamp(direction.y, -1.0, 1.0)) / PI
    );

    vec2 hazeUV = vec2(
        skyUV.x,
        min(skyUV.y, 0.48)
    );

    vec3 horizonColour = texture(fogSkyTex, hazeUV).rgb;
    vec3 backgroundColour = texture(fogSkyTex, skyUV).rgb;

    float backgroundMatch = smoothstep(
        230.0,
        fogEnd,
        cameraDistance
    );

    vec3 fogColour = mix(
        horizonColour,
        backgroundColour,
        backgroundMatch
    );

    return mix(litColour, fogColour, fogAmount);
}

void main() {

    if (shadowPass) {
        if (useAlphaMask &&
            texture(diffuseTex, IN.texCoord).a < alphaCutoff) {
            discard;
        }

        fragColour = vec4(1.0);
        return;
    }

    vec4 surfaceColour = GetSurfaceColour();

    if (useAlphaMask && surfaceColour.a < alphaCutoff) {
        discard;
    }

    vec3 surfaceNormal = IN.normal;

    if (useAlphaMask && !gl_FrontFacing) {
        surfaceNormal = -surfaceNormal;
    }

    vec3 litColour = ApplyLighting(
        surfaceColour.rgb,
        surfaceNormal
    );

    litColour += ApplyLampLighting(
        surfaceColour.rgb,
        surfaceNormal
    );

    litColour += materialEmission;

    fragColour = vec4(
        ApplyFog(litColour, IN.viewDirection),
        surfaceColour.a
    );
}
