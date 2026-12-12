#version 400
in vec3 position;
uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;
uniform sampler2D waterDepthTex;
uniform vec2 terrainOrigin;
uniform vec2 terrainSize;
uniform float waterTime;
out vec3 worldPosition;

float BaseWaterDepth(vec2 p) {
    vec2 uv = (p - terrainOrigin) / terrainSize;
    vec2 edgeUV = clamp(uv, vec2(0.0), vec2(1.0));
    vec2 packedDepth = textureLod(waterDepthTex, edgeUV, 0.0).rg;
    float encoded = dot(packedDepth, vec2(256.0, 1.0)) / 257.0;
    float depth = mix(-4.0, 8.0, encoded);
    float outsideDistance = length((uv - edgeUV) * terrainSize);
    return mix(depth, 8.0, smoothstep(0.0, 40.0, outsideDistance));
}

float ShoreWave(vec2 p, float depth) {
    float coastalMask = 1.0 - smoothstep(0.8, 2.4, abs(depth));
    float phase = 0.45 * sin(p.x * 0.035) + 0.35 * cos(p.y * 0.041);
    float wave = 0.24 * sin(waterTime * 0.85 + depth * 2.2 + phase)
               + 0.06 * sin(waterTime * 1.31 + depth * 3.1 - phase);
    return wave * coastalMask;
}

void main() {
    vec4 world = modelMatrix * vec4(position, 1.0);
    float depth = BaseWaterDepth(world.xz);
    world.y += ShoreWave(world.xz, depth);
    worldPosition = world.xyz;
    gl_Position = projMatrix * viewMatrix * world;
}
