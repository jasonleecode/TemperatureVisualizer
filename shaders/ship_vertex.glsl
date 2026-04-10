#version 330 core

// =========================================================
// ship_vertex.glsl — 船体顶点着色器
// 输入：位置、法线、温度
// 使用合并 MVP 矩阵，不依赖 1D 纹理
// =========================================================

layout(location = 0) in vec3  aPosition;
layout(location = 1) in vec3  aNormal;
layout(location = 2) in float aTemperature;

uniform mat4 uMVP;          // 合并 Model-View-Projection
uniform mat4 uModelMatrix;  // 仅模型矩阵（用于计算世界空间法线/位置）

out vec3  vFragPos;
out vec3  vNormal;
out float vTemperature;

void main() {
    vec4 worldPos = uModelMatrix * vec4(aPosition, 1.0);
    vFragPos     = worldPos.xyz;

    // 简单法线变换（假设无非均匀缩放）
    vNormal      = mat3(uModelMatrix) * aNormal;

    vTemperature = aTemperature;
    gl_Position  = uMVP * vec4(aPosition, 1.0);
}
