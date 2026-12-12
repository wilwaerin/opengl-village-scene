#version 400

uniform sampler2D skyboxTex;

in vec3 sampleDirection;

out vec4 fragColour;

void main() {
    vec3 direction = normalize(sampleDirection);

    const float PI = 3.14159265;

    float u = atan(direction.z, direction.x) / (2.0 * PI) + 0.5;
    float v = acos(clamp(direction.y, -1.0, 1.0)) / PI;

    fragColour = vec4(
        texture(skyboxTex, vec2(u, v)).rgb,
        1.0
    );
}
