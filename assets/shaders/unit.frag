#version 410 core

in vec3 vNormalWorld;

uniform vec4 uColor;
uniform vec3 uSunDir;

out vec4 FragColor;

void main() {
    float ndl = max(dot(normalize(vNormalWorld), normalize(uSunDir)), 0.0);
    float light = 0.35 + 0.65 * ndl;
    FragColor = vec4(uColor.rgb * light, uColor.a);
}
