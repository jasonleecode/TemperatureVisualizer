#version 330 core

// =========================================================
// ship_fragment.glsl — 船体片段着色器
// 温度→颜色映射（解析式 LUT，不依赖纹理采样器）
// + 简单 Blinn-Phong 光照（平行光）
// =========================================================

in vec3  vFragPos;
in vec3  vNormal;
in float vTemperature;

uniform float uTempMin;
uniform float uTempMax;

// 平行光（方向光，世界空间）
uniform vec3  uLightDir;    // 归一化光线方向（从片段指向光源）
uniform vec3  uCameraPos;   // 相机世界坐标（用于镜面反射）

out vec4 fragColor;

// ---- 解析式温度→颜色 LUT（蓝→青→绿→黄→红）----
vec3 tempToColor(float t) {
    t = clamp(t, 0.0, 1.0);
    if (t < 0.25) {
        return mix(vec3(0.0, 0.0, 1.0), vec3(0.0, 1.0, 1.0), t * 4.0);
    } else if (t < 0.5) {
        return mix(vec3(0.0, 1.0, 1.0), vec3(0.0, 1.0, 0.0), (t - 0.25) * 4.0);
    } else if (t < 0.75) {
        return mix(vec3(0.0, 1.0, 0.0), vec3(1.0, 1.0, 0.0), (t - 0.5) * 4.0);
    } else {
        return mix(vec3(1.0, 1.0, 0.0), vec3(1.0, 0.0, 0.0), (t - 0.75) * 4.0);
    }
}

void main() {
    float range = uTempMax - uTempMin;
    float t = clamp((vTemperature - uTempMin) / (range + 0.001), 0.0, 1.0);
    vec3 baseColor = tempToColor(t);

    // ---- Blinn-Phong ----
    vec3 norm     = normalize(vNormal);
    vec3 lightDir = normalize(uLightDir);
    vec3 viewDir  = normalize(uCameraPos - vFragPos);
    vec3 halfDir  = normalize(lightDir + viewDir);

    float ambient  = 0.28;
    float diff     = max(dot(norm, lightDir), 0.0) * 0.65;
    float spec     = pow(max(dot(norm, halfDir), 0.0), 48.0) * 0.3;

    vec3 result = (ambient + diff) * baseColor + vec3(spec);
    fragColor = vec4(result, 1.0);
}
