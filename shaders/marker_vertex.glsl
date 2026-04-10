#version 330 core

// =========================================================
// marker_vertex.glsl — 传感器标记点顶点着色器
// 渲染传感器位置为屏幕空间圆点（使用 gl_PointSize）
// =========================================================

layout(location = 0) in vec3  aPosition;     // 传感器 3D 位置
layout(location = 1) in float aTemperature;  // 传感器温度

uniform mat4  uMVP;        // model-view-projection（已合并）
uniform float uPointSize;  // 标记点的屏幕像素尺寸

out float vTemperature;

void main() {
    vTemperature = aTemperature;
    gl_Position  = uMVP * vec4(aPosition, 1.0);
    gl_PointSize = uPointSize;  // 需在 CPU 端开启 GL_PROGRAM_POINT_SIZE
}
