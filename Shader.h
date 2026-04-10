#pragma once

// =========================================================
// Shader.h — GLSL 着色器程序封装类
//
// 封装 QOpenGLShaderProgram，提供：
//   - 从 Qt 资源路径加载顶点/片段着色器
//   - 简洁的 Uniform 变量设置接口
// =========================================================

#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QMatrix3x3>
#include <QVector3D>
#include <QString>

class Shader {
public:
    Shader();
    ~Shader();

    // 禁止拷贝（着色器程序不可复制）
    Shader(const Shader&)            = delete;
    Shader& operator=(const Shader&) = delete;

    /**
     * @brief  从文件路径（支持 Qt 资源路径 :/...）加载并链接着色器
     * @param  vertexPath    顶点着色器路径，例如 ":/shaders/vertex.glsl"
     * @param  fragmentPath  片段着色器路径，例如 ":/shaders/fragment.glsl"
     * @return true 表示加载链接成功
     */
    bool load(const QString& vertexPath, const QString& fragmentPath);

    /** 绑定/激活此着色器程序 */
    void bind();

    /** 解绑着色器程序 */
    void release();

    /** 是否已成功链接 */
    bool isLinked() const;

    /** 返回编译/链接日志（调试用） */
    QString log() const;

    // ---- Uniform 设置接口 ----
    void setMat4 (const char* name, const QMatrix4x4& mat);
    void setMat3 (const char* name, const QMatrix3x3& mat);
    void setVec3 (const char* name, const QVector3D&  vec);
    void setFloat(const char* name, float             value);
    void setInt  (const char* name, int               value);

    /** 直接访问底层 QOpenGLShaderProgram（高级用途） */
    QOpenGLShaderProgram& program() { return m_program; }

private:
    QOpenGLShaderProgram m_program;
};
