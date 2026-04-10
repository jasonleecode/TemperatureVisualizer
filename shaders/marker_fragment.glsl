#version 330 core

// =========================================================
// marker_fragment.glsl — 传感器标记点片段着色器
// 将温度映射为颜色，绘制带圆形裁剪的点精灵
// =========================================================

in float vTemperature;

uniform float uTempMin;   // 颜色映射最低温度
uniform float uTempMax;   // 颜色映射最高温度

out vec4 fragColor;

// 与主着色器相同的 1D LUT 温度→颜色映射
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
    // 点精灵：圆形裁剪（超出半径 0.5 丢弃）
    vec2 coord = gl_PointCoord - vec2(0.5);
    float dist = length(coord);
    if (dist > 0.5) discard;

    // 温度归一化
    float range = uTempMax - uTempMin;
    float t = (range > 0.001) ? (vTemperature - uTempMin) / range : 0.5;

    vec3 color = tempToColor(t);

    // 外圈描边效果：边缘颜色加深
    float edge = smoothstep(0.35, 0.5, dist);
    color = mix(color, vec3(0.0), edge * 0.7);

    // 中心高亮点
    float center = 1.0 - smoothstep(0.0, 0.15, dist);
    color = mix(color, vec3(1.0), center * 0.4);

    fragColor = vec4(color, 1.0);
}
