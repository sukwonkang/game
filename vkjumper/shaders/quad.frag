#version 450
layout(location = 0) in vec4 vColor;
layout(location = 1) in vec2 vScreenUV;
layout(location = 2) in float vEffect;
layout(location = 3) in vec2 vLocalUV;
layout(push_constant) uniform FrameState {
    float time;
    float effectsEnabled;
    float daylight;
    float playerLightX;
    float playerLightY;
    float playerLightStrength;
} frame;
layout(set = 0, binding = 0) uniform sampler2D fontAtlas;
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

float fineGrain(vec2 uv, vec2 scale) {
    vec2 cell = floor(uv * scale);
    return hash21(cell + vec2(17.3, 41.7));
}

vec3 applyMaterial(vec3 base, vec2 uv, float material) {
    vec2 p = uv - 0.5;
    vec2 footprint = max(abs(dFdx(uv)), abs(dFdy(uv)));
    vec2 detailScale = min(vec2(180.0, 220.0),
                           vec2(0.8) / max(footprint, vec2(0.0001)));
    float edgeLight = pow(max(0.0, 1.0 - abs(p.x) * 2.0), 2.0);
    float topLight = 1.0 - smoothstep(0.0, 0.58, uv.y);
    float macro = fbm(uv * vec2(7.0, 9.0));
    float grain = fineGrain(uv, detailScale);
    float flecks = fineGrain(uv + 0.19, vec2(47.0, 63.0));
    float lighting = 0.83 + edgeLight * 0.12 + topLight * 0.1;

    if (material < 0.5) {
        float shell = smoothstep(0.0, 0.08, uv.x) *
                      smoothstep(0.0, 0.08, 1.0 - uv.x);
        float panel = 1.0 - smoothstep(0.025, 0.045, abs(uv.x - 0.5));
        float seam = 1.0 - smoothstep(0.004, 0.012, abs(uv.y - 0.57));
        float brushed = sin(uv.y * 170.0 + macro * 4.0) * 0.022;
        float scratches = smoothstep(0.82, 0.94,
            fineGrain(uv * vec2(1.0, 0.7), vec2(24.0, 34.0)));
        base *= lighting * (0.9 + macro * 0.15 + brushed + (grain - 0.5) * 0.085);
        base = mix(base, base * vec3(0.36, 0.6, 0.95), panel * 0.22);
        base = mix(base, base * vec3(1.25, 0.85, 0.42), seam * 0.26);
        base += vec3(0.32, 0.62, 1.0) * edgeLight * shell * 0.08;
        base *= 1.0 - scratches * 0.2;
        base += (grain - 0.5) * vec3(0.12, 0.18, 0.26);
    } else if (material < 1.5) {
        float scales = 0.5 + 0.5 * sin(uv.y * 71.0 + sin(uv.x * 26.0 + macro * 5.0));
        float mottling = fbm(uv * vec2(24.0, 31.0));
        float spots = smoothstep(0.68, 0.9,
            fineGrain(uv, vec2(22.0, 28.0)));
        base *= lighting * (0.76 + mottling * 0.3 + scales * 0.09);
        base = mix(base, base * vec3(1.22, 1.08, 0.91), spots * 0.42);
        base += vec3(0.09, 0.11, 0.14) * (grain - 0.5) * 0.55;
        base += vec3(0.22, 0.34, 0.42) * edgeLight * 0.07;
    } else if (material < 2.5) {
        float strataFrequency = min(92.0, 2.0 / max(footprint.y, 0.0001));
        float strata = sin(uv.y * strataFrequency + macro * 8.0) * 0.5 + 0.5;
        float pores = fineGrain(uv, detailScale);
        float crackNoise = fbm(uv * vec2(18.0, 14.0));
        float crackDistance =
            abs(fract(uv.x * 5.0 + crackNoise * 0.22) - 0.5) *
            (0.25 + 0.75 * abs(sin(uv.y * 7.0 + crackNoise * 9.0)));
        float crack = 1.0 - smoothstep(0.0, 0.025, crackDistance);
        base *= lighting * (0.78 + macro * 0.26 + strata * 0.1);
        base *= 0.92 + pores * 0.15;
        base = mix(base, base * vec3(0.29, 0.22, 0.17), crack * 0.65);
        base += vec3(0.08, 0.052, 0.027) * (grain - 0.5) * 0.4;
    } else if (material < 3.5) {
        float brushFrequency = min(480.0, 2.0 / max(footprint.y, 0.0001));
        float brushed = sin(uv.y * brushFrequency + macro * 8.0) * 0.035;
        float rivetX = abs(fract(uv.x * 8.0) - 0.5);
        float rivetY = abs(fract(uv.y * 2.0) - 0.5);
        float rivet = 1.0 - smoothstep(0.032, 0.07, length(vec2(rivetX, rivetY)));
        base *= lighting * (0.82 + macro * 0.14 + brushed + (grain - 0.5) * 0.055);
        base += vec3(0.35, 0.39, 0.44) * rivet * 0.22;
        base *= 0.94 + flecks * 0.12;
    } else if (material < 4.5) {
        float bands = sin(uv.y * 39.0 + macro * 4.0) * 0.5 + 0.5;
        float facets = fbm(uv * vec2(13.0, 19.0));
        float glint = pow(max(0.0, sin(uv.x * 31.0 + uv.y * 17.0 + macro * 6.0)), 18.0);
        base *= 0.79 + facets * 0.21 + bands * 0.12;
        base += vec3(0.54, 0.82, 1.0) * glint * 0.23;
        base += vec3(0.42, 0.68, 0.86) * edgeLight * 0.11;
        base *= 0.96 + (grain - 0.5) * 0.06;
    } else if (material < 5.5) {
        float bands = 0.5 + 0.5 * sin(uv.y * 52.0 - uv.x * 23.0 + macro * 7.0);
        float pulse = 0.88 + 0.12 * sin(frame.time * 2.6 + macro * 5.0);
        float filament = pow(max(0.0, sin(uv.x * 46.0 + uv.y * 19.0 + frame.time * 1.8)), 8.0);
        base *= 0.75 + bands * 0.2;
        base += base * (bands * 0.12 + filament * 0.3) * pulse;
        base += vec3(0.3, 0.66, 0.88) * edgeLight * 0.18 * pulse;
        base *= 0.96 + flecks * 0.08;
    } else if (material < 6.5) {
        float flow = uv.x * 34.0 + uv.y * 11.0
                   + sin(uv.y * 18.0 + frame.time * 1.2) * 1.8
                   - frame.time * 1.1;
        float ripple = pow(0.5 + 0.5 * sin(flow), 9.0);
        float caustic = pow(0.5 + 0.5 * sin(uv.x * 17.0 + uv.y * 26.0
                                            + macro * 6.0 + frame.time * 1.6), 8.0);
        float depth = 0.78 + 0.22 * (1.0 - uv.y);
        base *= depth * (0.78 + macro * 0.19 + ripple * 0.18);
        base += vec3(0.35, 0.82, 1.0) * (caustic * 0.26 + ripple * 0.16);
        base += vec3(0.58, 0.9, 1.0) * edgeLight * 0.15;
    } else {
        float flow = uv.x * 16.0 - uv.y * 27.0 + frame.time * 0.72;
        float molten = fbm(uv * vec2(11.0, 17.0)
                           + vec2(frame.time * 0.12, -frame.time * 0.18));
        float veins = pow(max(0.0, sin(flow + molten * 8.0)), 10.0);
        float surfaceWave = sin(uv.x * 24.0 + frame.time * 1.3 + molten * 5.0);
        float surface = exp(-abs(uv.y * 8.0 - 0.7 - surfaceWave * 0.22) * 5.0);
        float pulse = 0.88 + 0.12 * sin(frame.time * 2.1 + molten * 8.0);
        base *= (0.66 + molten * 0.44 + veins * 0.28) * pulse;
        base += vec3(1.0, 0.58, 0.08) * (veins * 0.42 + surface * 0.32);
        base += vec3(1.0, 0.2, 0.025) * edgeLight * 0.2;
    }
    return clamp(base, 0.0, 1.0);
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
    float night = 1.0 - frame.daylight;
    base += deepNebula * cloudMask * (0.025 + night * (0.13 + detail * 0.11));
    base += hotNebula * innerGlow * (0.025 + night * 0.12);

    float ribbon = p.y
        - 0.12 * sin(p.x * 3.2 + drift * 1.8 + warp.x * 2.0)
        - 0.045 * sin(p.x * 8.0 - drift * 1.2 + warp.y);
    float aurora = exp(-abs(ribbon) * 15.0) * smoothstep(0.35, 0.76, detail);
    base += vec3(0.08, 0.43, 0.62) * aurora * (0.025 + night * 0.19);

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
    base += starColor * starGlow * twinkle * mix(0.04, 0.24, night);
    base += starColor * starCore * twinkle * mix(0.06, 0.85, night);

    vec2 distantGrid = uv * vec2(94.0, 59.0) + 0.37;
    vec2 distantCell = floor(distantGrid);
    vec2 distantLocal = fract(distantGrid) - 0.5;
    float distantSeed = hash21(distantCell + 91.7);
    float distantDistance = length(distantLocal);
    float distantStar = (1.0 - smoothstep(0.018, 0.11, distantDistance))
                      * step(0.989, distantSeed);
    base += vec3(0.68, 0.78, 1.0) * distantStar * mix(0.04, 0.36, night);

    float vignette = smoothstep(0.28, 0.92, length((uv - 0.5) * vec2(1.0, 1.08)));
    base *= 1.0 - 0.23 * vignette;
    float grain = hash21(gl_FragCoord.xy + floor(frame.time * 24.0)) - 0.5;
    base += grain / 255.0;
    return base;
}

vec3 applyPlayerLight(vec3 color) {
    if (frame.playerLightStrength <= 0.0) return color;

    vec2 offset = (vScreenUV - vec2(frame.playerLightX, frame.playerLightY))
                * vec2(1.777, 1.0);
    float distance = length(offset);
    float falloff = 1.0 - smoothstep(0.015, 0.12, distance);
    float intensity = frame.playerLightStrength * falloff * 0.72;
    color = color * (1.0 + intensity * 0.55)
          + vec3(1.0, 0.79, 0.56) * intensity * 0.24;
    return clamp(color, 0.0, 1.0);
}

void main() {
    if (vEffect < -0.5) {
        float coverage = texture(fontAtlas, vLocalUV).r;
        float alpha = vColor.a * coverage;
        if (alpha < 0.002) discard;
        outColor = vec4(vColor.rgb, alpha);
        return;
    }

    if (frame.effectsEnabled < 0.5) {
        outColor = vec4(applyPlayerLight(vColor.rgb), vColor.a);
        return;
    }

    vec3 color = vColor.rgb;
    float alpha = vColor.a;
    if (vEffect > 0.5) {
        if (vEffect < 1.5)
            color = drawBackground(color, vScreenUV);
        else {
            float material = vEffect - 2.0;
            if (material < 0.5) {
                float shoulderWidth = mix(0.29, 0.47, smoothstep(0.05, 0.35, vLocalUV.y));
                shoulderWidth *= 1.0 - 0.3 * smoothstep(0.78, 1.0, vLocalUV.y);
                float edge = abs(vLocalUV.x - 0.5) - shoulderWidth;
                alpha *= 1.0 - smoothstep(-0.02, 0.025, edge);
            } else if (material < 1.5) {
                float bodyWidth = mix(0.34, 0.49, smoothstep(0.03, 0.36, vLocalUV.y));
                bodyWidth *= 1.0 - 0.14 * smoothstep(0.78, 1.0, vLocalUV.y);
                float edge = abs(vLocalUV.x - 0.5) - bodyWidth;
                alpha *= 1.0 - smoothstep(-0.02, 0.025, edge);
            }
            if (alpha < 0.01) discard;
            color = applyMaterial(color, vLocalUV, vEffect - 2.0);
        }
    } else {
        vec2 centered = (vScreenUV - 0.5) * 1.1;
        float vignette = smoothstep(0.35, 0.95, length(centered));
        vec2 lightOffset = (vScreenUV - vec2(0.32, 0.23)) * vec2(1.0, 1.1);
        float keyLight = 1.0 - smoothstep(0.08, 0.72, length(lightOffset));
        color *= 1.0 + 0.045 * keyLight - 0.075 * vignette;
        color = mix(color, color * vec3(1.0, 0.84, 0.66), keyLight * 0.42);
    }
    color = applyPlayerLight(color);
    outColor = vec4(color, alpha);
}
