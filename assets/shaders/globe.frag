#version 410 core

in vec2 vUV;
in vec3 vNormal;

uniform sampler2D uEarth;
uniform vec3 uSunDir;

out vec4 FragColor;

void main() {
    vec3 albedo = texture(uEarth, vUV).rgb;
    float ndl = max(dot(normalize(vNormal), normalize(uSunDir)), 0.0);
    float light = 0.45 + 0.55 * ndl;
    FragColor = vec4(albedo * light, 1.0);
}
