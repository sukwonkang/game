#version 450
layout(location = 0) in vec4 vColor;
layout(location = 1) in vec2 vScreenUV;
layout(location = 2) in float vEffect;
layout(push_constant) uniform FrameState {
    float time;
    float effectsEnabled;
} frame;
layout(location = 0) out vec4 outColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 345.45));
    p += dot(p, p + 34.345);
    return fract(p.x * p.y);
}

float noise2(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float value = 0.0;
    float amplitude = 0.5;
    mat2 turn = mat2(1.6, 1.2, -1.2, 1.6);
    for (int octave = 0; octave < 4; ++octave) {
        value += amplitude * noise2(p);
        p = turn * p + vec2(13.7, 9.2);
        amplitude *= 0.5;
    }
    return value;
}

vec3 drawBackground(vec3 base, vec2 uv) {
    vec2 p = (uv - 0.5) * vec2(1.65, 1.0);
    float drift = frame.time * 0.018;

    vec2 warp = vec2(
        fbm(p * 2.1 + vec2(drift, -drift * 0.45)),
        fbm(p * 2.1 + vec2(-drift * 0.35, drift) + 17.3)
    );
    vec2 q = p + (warp - 0.5) * 0.9;
    float clouds = fbm(q * 3.2 + vec2(drift * 0.7, -drift * 0.3));
    float detail = fbm(q * 7.1 - vec2(drift * 0.5, drift * 0.8));
    float cloudMask = smoothstep(0.37, 0.76, clouds * 0.78 + detail * 0.22);
    float ridges = 1.0 - abs(detail * 2.0 - 1.0);
    float innerGlow = smoothstep(0.48, 0.92, clouds + ridges * 0.12) * cloudMask;

    vec3 deepNebula = mix(vec3(0.10, 0.20, 0.58), vec3(0.58, 0.13, 0.48), warp.x);
    vec3 hotNebula = mix(vec3(0.18, 0.56, 0.88), vec3(0.96, 0.39, 0.23), warp.y);
    base += deepNebula * cloudMask * (0.13 + detail * 0.11);
    base += hotNebula * innerGlow * 0.12;

    float ribbon = p.y
        - 0.12 * sin(p.x * 3.2 + drift * 1.8 + warp.x * 2.0)
        - 0.045 * sin(p.x * 8.0 - drift * 1.2 + warp.y);
    float aurora = exp(-abs(ribbon) * 15.0) * smoothstep(0.35, 0.76, detail);
    base += vec3(0.08, 0.43, 0.62) * aurora * 0.19;

    vec2 starGrid = uv * vec2(210.0, 132.0);
    vec2 starCell = floor(starGrid);
    vec2 starLocal = fract(starGrid) - 0.5;
    float starSeed = hash21(starCell);
    float starDistance = length(starLocal);
    float starMask = step(0.9968, starSeed);
    float starGlow = (1.0 - smoothstep(0.025, 0.24, starDistance)) * starMask;
    float starCore = (1.0 - smoothstep(0.008, 0.035, starDistance)) * starMask;
    float twinkle = 0.55 + 0.45 * sin(frame.time * (1.1 + starSeed * 2.8) + starSeed * 41.0);
    vec3 starColor = mix(vec3(0.48, 0.72, 1.0), vec3(1.0, 0.82, 0.62),
                         hash21(starCell + 8.0));
    base += starColor * starGlow * twinkle * 0.24;
    base += starColor * starCore * twinkle * 0.85;

    vec2 distantGrid = uv * vec2(94.0, 59.0) + 0.37;
    vec2 distantCell = floor(distantGrid);
    vec2 distantLocal = fract(distantGrid) - 0.5;
    float distantSeed = hash21(distantCell + 91.7);
    float distantDistance = length(distantLocal);
    float distantStar = (1.0 - smoothstep(0.018, 0.11, distantDistance))
                      * step(0.989, distantSeed);
    base += vec3(0.68, 0.78, 1.0) * distantStar * 0.36;

    vec2 sunOffset = (uv - vec2(0.19, 0.21)) * vec2(1.0, 1.2);
    float sunGlow = exp(-dot(sunOffset, sunOffset) * 10.0);
    float sunRay = pow(max(0.0, 1.0 - abs(sunOffset.y + sunOffset.x * 0.28)), 18.0);
    base += vec3(0.95, 0.48, 0.2) * (sunGlow * 0.11 + sunRay * 0.018);

    float vignette = smoothstep(0.28, 0.92, length((uv - 0.5) * vec2(1.0, 1.08)));
    base *= 1.0 - 0.23 * vignette;
    float grain = hash21(gl_FragCoord.xy + floor(frame.time * 24.0)) - 0.5;
    base += grain / 255.0;
    return base;
}

void main() {
    if (frame.effectsEnabled < 0.5) {
        outColor = vColor;
        return;
    }

    vec3 color = vColor.rgb;
    if (vEffect > 0.5) {
        color = drawBackground(color, vScreenUV);
    } else {
        vec2 centered = (vScreenUV - 0.5) * 1.1;
        float vignette = smoothstep(0.35, 0.95, length(centered));
        vec2 lightOffset = (vScreenUV - vec2(0.32, 0.23)) * vec2(1.0, 1.1);
        float keyLight = 1.0 - smoothstep(0.08, 0.72, length(lightOffset));
        color *= 1.0 + 0.045 * keyLight - 0.075 * vignette;
        color = mix(color, color * vec3(1.0, 0.84, 0.66), keyLight * 0.42);
    }
    outColor = vec4(color, vColor.a);
}
