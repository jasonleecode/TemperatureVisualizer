#version 330 core

// =========================================================
// 顶点着色器 — 温度数据传递
// 输入：顶点位置、法线、温度属性
// 输出：世界空间片段位置、法线、温度值
// =========================================================

// 顶点属性（与 VBO 布局对应）
layout(location = 0) in vec3 aPosition;     // 顶点位置（模型空间）
layout(location = 1) in vec3 aNormal;       // 顶点法线（模型空间）
layout(location = 2) in float aTemperature; // 顶点温度值（摄氏度）

// MVP 变换矩阵
uniform mat4 uModel;        // 模型矩阵：模型空间 → 世界空间
uniform mat4 uView;         // 视图矩阵：世界空间 → 相机空间
uniform mat4 uProjection;   // 投影矩阵：相机空间 → 裁剪空间
uniform mat3 uNormalMatrix; // 法线矩阵：transpose(inverse(model)) 用于正确变换法线

// 传递到片段着色器的插值数据
out vec3  vFragPos;      // 世界空间片段位置（用于光照计算）
out vec3  vNormal;       // 世界空间法线（插值后需在片段着色器中重新归一化）
out float vTemperature;  // 插值后的温度值（摄氏度）

void main() {
    // 将顶点变换到世界空间
    vec4 worldPos = uModel * vec4(aPosition, 1.0);
    vFragPos = worldPos.xyz;

    // 将法线变换到世界空间（使用法线矩阵避免非均匀缩放导致的变形）
    vNormal = uNormalMatrix * aNormal;

    // 温度值直接传递（在各顶点之间插值）
    vTemperature = aTemperature;

    // 最终裁剪空间位置
    gl_Position = uProjection * uView * worldPos;
}
