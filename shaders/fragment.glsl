#version 330 core

// =========================================================
// 片段着色器 — 温度到颜色映射 + Blinn-Phong 光照
// 1. 将插值温度归一化到 [0,1]
// 2. 从 1D 颜色查找表（LUT）采样颜色
// 3. 应用 Blinn-Phong 光照模型
// =========================================================

// 来自顶点着色器的插值数据
in vec3  vFragPos;
in vec3  vNormal;
in float vTemperature;

// 颜色查找表（1D 纹理，蓝→青→绿→黄→红）
uniform sampler1D uColorLUT;

// 温度归一化范围（由 UI 滑块控制）
uniform float uTempMin;   // 映射到蓝色的温度（°C）
uniform float uTempMax;   // 映射到红色的温度（°C）

// 光照参数（世界空间）
uniform vec3 uLightPos;   // 点光源位置
uniform vec3 uViewPos;    // 相机位置（用于镜面反射）

// 输出颜色
out vec4 FragColor;

void main() {
    // ---- 步骤 1：温度归一化 ----
    // 将温度线性映射到 [0, 1]，超出范围部分夹紧
    float range = uTempMax - uTempMin;
    float t = clamp((vTemperature - uTempMin) / (range + 0.001), 0.0, 1.0);

    // ---- 步骤 2：从 LUT 采样基础颜色 ----
    // t=0 → 蓝色（低温），t=1 → 红色（高温）
    vec3 baseColor = texture(uColorLUT, t).rgb;

    // ---- 步骤 3：Blinn-Phong 光照模型 ----
    vec3 norm     = normalize(vNormal);
    vec3 lightDir = normalize(uLightPos - vFragPos);
    vec3 viewDir  = normalize(uViewPos  - vFragPos);
    vec3 halfDir  = normalize(lightDir  + viewDir);   // 半程向量（Blinn 优化）

    // 环境光：防止完全黑暗区域
    float ambientStrength = 0.25;
    vec3 ambient = ambientStrength * baseColor;

    // 漫反射：Lambert 模型
    float diff    = max(dot(norm, lightDir), 0.0);
    vec3  diffuse = diff * baseColor;

    // 镜面反射：Blinn-Phong，高光颜色为白色
    float specStrength = 0.45;
    float spec    = pow(max(dot(norm, halfDir), 0.0), 64.0);
    vec3  specular = specStrength * spec * vec3(1.0, 1.0, 1.0);

    // ---- 最终颜色合成 ----
    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
