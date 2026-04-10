#include "Shader.h"
#include <QDebug>

// =========================================================
// Shader.cpp — GLSL 着色器程序实现
// =========================================================

Shader::Shader()  = default;
Shader::~Shader() = default;

bool Shader::load(const QString& vertexPath, const QString& fragmentPath) {
    // ---- 编译顶点着色器 ----
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertexPath)) {
        qCritical() << "[Shader] 顶点着色器编译失败:"
                    << "\n  文件:" << vertexPath
                    << "\n  错误:" << m_program.log();
        return false;
    }

    // ---- 编译片段着色器 ----
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragmentPath)) {
        qCritical() << "[Shader] 片段着色器编译失败:"
                    << "\n  文件:" << fragmentPath
                    << "\n  错误:" << m_program.log();
        return false;
    }

    // ---- 链接着色器程序 ----
    if (!m_program.link()) {
        qCritical() << "[Shader] 着色器程序链接失败:" << m_program.log();
        return false;
    }

    qDebug() << "[Shader] 着色器程序加载成功";
    return true;
}

void Shader::bind() {
    m_program.bind();
}

void Shader::release() {
    m_program.release();
}

bool Shader::isLinked() const {
    return m_program.isLinked();
}

QString Shader::log() const {
    return m_program.log();
}

// ---- Uniform 设置实现 ----

void Shader::setMat4(const char* name, const QMatrix4x4& mat) {
    m_program.setUniformValue(name, mat);
}

void Shader::setMat3(const char* name, const QMatrix3x3& mat) {
    m_program.setUniformValue(name, mat);
}

void Shader::setVec3(const char* name, const QVector3D& vec) {
    m_program.setUniformValue(name, vec);
}

void Shader::setFloat(const char* name, float value) {
    m_program.setUniformValue(name, value);
}

void Shader::setInt(const char* name, int value) {
    m_program.setUniformValue(name, value);
}
