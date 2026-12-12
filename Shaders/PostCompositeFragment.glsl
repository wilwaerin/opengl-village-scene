#version 400

uniform sampler2D sceneTex;
uniform sampler2D bloomTex;

uniform bool useBloom;
uniform bool useColourCorrection;
uniform float bloomStrength;

in vec2 uv;
out vec4 fragColour;

void main() {
    vec3 colour = texture(sceneTex, uv).rgb;

    if (useBloom) {
        colour += texture(bloomTex, uv).rgb * bloomStrength;
    }

    if (useColourCorrection) {

        colour *= vec3(1.02, 1.0, 0.98);

        float luminance = dot(
            colour,
            vec3(0.2126, 0.7152, 0.0722)
        );

        colour = mix(vec3(luminance), colour, 1.06);

        colour = (colour - 0.5) * 1.04 + 0.5;
    }

    fragColour = vec4(clamp(colour, 0.0, 1.0), 1.0);
}
