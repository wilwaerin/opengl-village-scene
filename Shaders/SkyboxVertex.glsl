#version 400

in vec3 position;

uniform mat4 viewMatrix;
uniform mat4 projMatrix;

out vec3 sampleDirection;

void main() {

    vec2 screenPosition = position.xy * 2.0;

    vec4 viewPosition =
        inverse(projMatrix) * vec4(screenPosition, 1.0, 1.0);

    sampleDirection =
        transpose(mat3(viewMatrix)) * viewPosition.xyz;

    gl_Position = vec4(screenPosition, 1.0, 1.0);
}
