#version 450
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inColor;
layout(location = 2) in float inEffect;
layout(location = 3) in vec2 inLocalUV;
layout(location = 0) out vec4 vColor;
layout(location = 1) out vec2 vScreenUV;
layout(location = 2) out float vEffect;
layout(location = 3) out vec2 vLocalUV;
void main() {
    gl_Position = vec4(inPos, 0.0, 1.0);
    vColor = inColor;
    vScreenUV = inPos * 0.5 + 0.5;
    vEffect = inEffect;
    vLocalUV = inLocalUV;
}
