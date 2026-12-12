#version 400

uniform sampler2D sourceTex;
uniform vec2 texelStep;

in vec2 uv;
out vec4 fragColour;

void main() {
    const float weights[5] = float[5](
        0.2270270270, 0.1945945946, 0.1216216216,
        0.0540540541, 0.0162162162
    );
    vec3 colour = texture(sourceTex, uv).rgb * weights[0];
    for (int i = 1; i < 5; ++i) {
        vec2 offset = texelStep * float(i);
        colour += (texture(sourceTex, uv + offset).rgb +
                   texture(sourceTex, uv - offset).rgb) * weights[i];
    }
    fragColour = vec4(colour, 1.0);
}
