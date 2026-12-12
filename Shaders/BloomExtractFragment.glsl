#version 400

uniform sampler2D sceneTex;
uniform float threshold;

in vec2 uv;
out vec4 fragColour;

void main() {
    vec3 colour = texture(sceneTex, uv).rgb;

    float brightness = dot(
        colour,
        vec3(0.2126, 0.7152, 0.0722)
    );

    float mask = smoothstep(
        threshold,
        threshold + 0.25,
        brightness
    );

    fragColour = vec4(colour * mask, 1.0);
}
