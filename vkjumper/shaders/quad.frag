#version 450
layout(location = 0) in vec4 vColor;
layout(location = 1) in vec2 vScreenUV;
layout(location = 0) out vec4 outColor;
void main() {
    vec2 centered = (vScreenUV - 0.5) * 1.1;
    float edgeShade = smoothstep(0.35, 0.85, length(centered));
    vec2 lightOffset = (vScreenUV - vec2(0.32, 0.23)) * vec2(1.0, 1.1);
    float keyLight = 1.0 - smoothstep(0.08, 0.72, length(lightOffset));
    vec3 shadedColor = vColor.rgb * (1.0 + 0.045 * keyLight - 0.075 * edgeShade);
    vec3 warmSunlight = shadedColor * vec3(1.0, 0.78, 0.52);
    vec3 litColor = mix(shadedColor, warmSunlight, keyLight * 0.55);
    outColor = vec4(litColor, vColor.a);
}
