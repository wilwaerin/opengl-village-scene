#version 400

in vec3 position;
in vec2 texCoord;
in vec3 normal;

in vec4 jointWeights;
in ivec4 jointIndices;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

uniform bool useSkinning;
uniform mat4 joints[64];

out Vertex {
    vec2 texCoord;
    vec3 normal;
    float worldHeight;
    vec2 worldXZ;
    vec3 viewDirection;
} OUT;

void main() {
    vec4 localPosition = vec4(position, 1.0);
    vec3 localNormal = normal;

    if (useSkinning) {
        mat4 skin = mat4(0.0);
        float totalWeight = 0.0;

        for (int i = 0; i < 4; ++i) {
            int joint = jointIndices[i];
            float weight = jointWeights[i];

            if (weight > 0.0 && joint >= 0 && joint < 64) {
                skin += joints[joint] * weight;
                totalWeight += weight;
            }
        }

        if (totalWeight > 0.0001) {
            skin /= totalWeight;

            localPosition = skin * localPosition;
            localNormal = mat3(skin) * localNormal;
        }
    }

    vec4 worldPosition = modelMatrix * localPosition;
    vec4 viewPosition = viewMatrix * worldPosition;

    gl_Position = projMatrix * viewPosition;

    OUT.texCoord = texCoord;

    if (useSkinning) {
        OUT.texCoord.y = 1.0 - OUT.texCoord.y;
    }

    OUT.worldHeight = worldPosition.y;
    OUT.worldXZ = worldPosition.xz;

    mat3 normalMatrix =
        transpose(inverse(mat3(modelMatrix)));

    OUT.normal = normalize(normalMatrix * localNormal);

    OUT.viewDirection =
        transpose(mat3(viewMatrix)) * viewPosition.xyz;
}
