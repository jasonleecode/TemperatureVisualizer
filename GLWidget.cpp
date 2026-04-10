#include "GLWidget.h"

#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>

#include <algorithm>
#include <limits>
#include <numeric>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =========================================================
// 构造 / 析构
// =========================================================

GLWidget::GLWidget(QWidget* parent)
    : QOpenGLWidget(parent)
    , m_posNormVBO(QOpenGLBuffer::VertexBuffer)
    , m_tempVBO   (QOpenGLBuffer::VertexBuffer)
    , m_ebo       (QOpenGLBuffer::IndexBuffer)
    , m_timer     (new QTimer(this))
{
    m_timer->setInterval(100);
    connect(m_timer, &QTimer::timeout, this, &GLWidget::onTimerTimeout);
    setFocusPolicy(Qt::StrongFocus);
}

GLWidget::~GLWidget() {
    makeCurrent();
    m_vao.destroy();
    m_posNormVBO.destroy();
    m_tempVBO.destroy();
    m_ebo.destroy();
    delete m_colorLUT;
    m_colorLUT = nullptr;
    doneCurrent();
}

// =========================================================
// 动画控制
// =========================================================

void GLWidget::startAnimation()  { if (!m_timer->isActive()) m_timer->start(); }
void GLWidget::pauseAnimation()  { m_timer->stop(); }
void GLWidget::toggleAnimation() {
    m_timer->isActive() ? m_timer->stop() : m_timer->start();
}
bool GLWidget::isRunning() const { return m_timer->isActive(); }

void GLWidget::setTempDisplayMin(float v) { m_tempDisplayMin = v; if (m_initialized) update(); }
void GLWidget::setTempDisplayMax(float v) { m_tempDisplayMax = v; if (m_initialized) update(); }

// =========================================================
// 仿真参数槽
// =========================================================

void GLWidget::setTimeStep(float step) {
    m_timeStep = std::max(0.005f, step);
}

void GLWidget::setWaveAmp1(float amp) { m_waveAmp1 = amp; }
void GLWidget::setWaveAmp2(float amp) { m_waveAmp2 = amp; }
void GLWidget::setWaveAmp3(float amp) { m_waveAmp3 = amp; }

void GLWidget::setWireframe(bool on) {
    m_wireframe = on;
    if (m_initialized) update();
}

void GLWidget::resetRotation() {
    m_rotX = 20.0f;
    m_rotY = -30.0f;
    m_distance = 3.5f;
    if (m_initialized) update();
}

void GLWidget::setSphereResolution(int rings, int sectors) {
    if (!m_initialized) return;
    if (rings == m_sphereRings && sectors == m_sphereSectors) return;

    const bool wasRunning = m_timer->isActive();
    m_timer->stop();

    m_sphereRings   = rings;
    m_sphereSectors = sectors;

    // 重建 CPU 端数据
    generateSphere(rings, sectors);
    m_temperatures.assign(m_vertexData.size(), 50.0f);
    updateTemperatureData();

    // 重建 GPU 端缓冲区（必须在正确的 GL 上下文中）
    makeCurrent();

    m_vao.destroy();
    m_posNormVBO.destroy();
    m_tempVBO.destroy();
    m_ebo.destroy();

    // 重新创建（setupBuffers 内部会调用 create()）
    m_posNormVBO = QOpenGLBuffer(QOpenGLBuffer::VertexBuffer);
    m_tempVBO    = QOpenGLBuffer(QOpenGLBuffer::VertexBuffer);
    m_ebo        = QOpenGLBuffer(QOpenGLBuffer::IndexBuffer);

    setupBuffers();
    doneCurrent();

    if (wasRunning) m_timer->start();
    update();

    qDebug() << "[GLWidget] 球体分辨率更新：" << rings << "×" << sectors
             << "，顶点数：" << m_vertexData.size();
}

// =========================================================
// QOpenGLWidget 回调
// =========================================================

void GLWidget::initializeGL() {
    initializeOpenGLFunctions(); // 初始化 QOpenGLFunctions_3_3_Core

    glClearColor(0.10f, 0.11f, 0.13f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    if (!m_shader.load(":/shaders/vertex.glsl", ":/shaders/fragment.glsl")) {
        qCritical() << "[GLWidget] 着色器加载失败！";
        return;
    }

    generateSphere(m_sphereRings, m_sphereSectors);
    m_temperatures.assign(m_vertexData.size(), 50.0f);
    updateTemperatureData();
    setupBuffers();
    createColorLUT();

    m_initialized = true;
    m_timer->start();

    qDebug() << "[GLWidget] 初始化完成，顶点=" << m_vertexData.size()
             << "，三角形=" << m_indexCount / 3;
}

void GLWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_aspectRatio = (h > 0) ? static_cast<float>(w) / h : 1.0f;
}

void GLWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!m_initialized || !m_shader.isLinked()) return;

    // ---- 线框模式（OpenGL 3.3 Core 支持 glPolygonMode）----
    if (m_wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    // ---- 上传温度数据到动态 VBO ----
    m_tempVBO.bind();
    m_tempVBO.write(0, m_temperatures.data(),
                    static_cast<int>(m_temperatures.size() * sizeof(float)));
    m_tempVBO.release();

    // ---- MVP 矩阵 ----
    QMatrix4x4 model;
    model.rotate(m_rotX, 1.0f, 0.0f, 0.0f);
    model.rotate(m_rotY, 0.0f, 1.0f, 0.0f);

    QMatrix4x4 view;
    view.lookAt(QVector3D(0.0f, 0.0f, m_distance),
                QVector3D(0.0f, 0.0f, 0.0f),
                QVector3D(0.0f, 1.0f, 0.0f));

    QMatrix4x4 projection;
    projection.perspective(45.0f, m_aspectRatio, 0.1f, 100.0f);

    // ---- 着色器 Uniform ----
    m_shader.bind();
    m_shader.setMat4("uModel",        model);
    m_shader.setMat4("uView",         view);
    m_shader.setMat4("uProjection",   projection);
    m_shader.setMat3("uNormalMatrix", model.normalMatrix());
    m_shader.setFloat("uTempMin",     m_tempDisplayMin);
    m_shader.setFloat("uTempMax",     m_tempDisplayMax);
    m_shader.setVec3("uLightPos",     QVector3D(3.5f, 3.5f, 5.0f));
    m_shader.setVec3("uViewPos",      QVector3D(0.0f, 0.0f, m_distance));

    glActiveTexture(GL_TEXTURE0);
    m_colorLUT->bind();
    m_shader.setInt("uColorLUT", 0);

    // ---- 绘制 ----
    {
        QOpenGLVertexArrayObject::Binder vaoBinder(&m_vao);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    }

    m_colorLUT->release();
    m_shader.release();

    // ---- 还原多边形模式 ----
    if (m_wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

// =========================================================
// 鼠标 / 滚轮
// =========================================================

void GLWidget::mousePressEvent(QMouseEvent* event) {
    m_lastMousePos = event->pos();
    event->accept();
}

void GLWidget::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        m_rotY += (event->pos().x() - m_lastMousePos.x()) * 0.5f;
        m_rotX += (event->pos().y() - m_lastMousePos.y()) * 0.5f;
        m_rotX = qBound(-88.0f, m_rotX, 88.0f);
        if (!m_timer->isActive()) update();
    }
    m_lastMousePos = event->pos();
    event->accept();
}

void GLWidget::wheelEvent(QWheelEvent* event) {
    m_distance -= event->angleDelta().y() / 120.0f * 0.25f;
    m_distance = qBound(1.5f, m_distance, 8.0f);
    if (!m_timer->isActive()) update();
    event->accept();
}

// =========================================================
// 定时器：更新温度 → 发信号 → 触发重绘
// =========================================================

void GLWidget::onTimerTimeout() {
    m_time += m_timeStep;
    updateTemperatureData();

    // 发出统计信号（供 MainWindow 标签 和 TempHistoryWidget 使用）
    emit temperatureRangeChanged(m_currentMinTemp, m_currentMaxTemp, m_currentAvgTemp);

    // 发出完整温度数组（供 HeatMap2DWidget 使用）
    emit temperatureDataUpdated(
        QVector<float>(m_temperatures.begin(), m_temperatures.end()),
        m_sphereRings,
        m_sphereSectors
    );

    update();
}

// =========================================================
// 球体生成
// =========================================================

void GLWidget::generateSphere(int rings, int sectors) {
    m_vertexData.clear();
    m_indices.clear();
    m_vertexData.reserve(static_cast<size_t>(rings * sectors));

    const float rStep = 1.0f / (rings   - 1);
    const float sStep = 1.0f / (sectors - 1);

    for (int r = 0; r < rings; r++) {
        for (int s = 0; s < sectors; s++) {
            const float phi   = static_cast<float>(M_PI)        * r * rStep;
            const float theta = 2.0f * static_cast<float>(M_PI) * s * sStep;
            const float x =  std::cos(theta) * std::sin(phi);
            const float y =  std::cos(phi);
            const float z =  std::sin(theta) * std::sin(phi);
            m_vertexData.push_back({x, y, z, x, y, z});
        }
    }

    m_indices.reserve(static_cast<size_t>((rings - 1) * (sectors - 1) * 6));
    for (int r = 0; r < rings - 1; r++) {
        for (int s = 0; s < sectors - 1; s++) {
            const auto a = static_cast<unsigned int>( r      * sectors + s    );
            const auto b = static_cast<unsigned int>( r      * sectors + s + 1);
            const auto c = static_cast<unsigned int>((r + 1) * sectors + s    );
            const auto d = static_cast<unsigned int>((r + 1) * sectors + s + 1);
            m_indices.insert(m_indices.end(), {a, c, b, b, c, d});
        }
    }
}

// =========================================================
// GPU 缓冲区
// =========================================================

void GLWidget::setupBuffers() {
    std::vector<float> flat;
    flat.reserve(m_vertexData.size() * 6);
    for (const auto& v : m_vertexData) {
        flat.insert(flat.end(), {v.px, v.py, v.pz, v.nx, v.ny, v.nz});
    }

    m_vao.create();
    m_posNormVBO.create();
    m_tempVBO.create();
    m_ebo.create();

    QOpenGLVertexArrayObject::Binder vaoBinder(&m_vao);

    m_posNormVBO.bind();
    m_posNormVBO.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_posNormVBO.allocate(flat.data(), static_cast<int>(flat.size() * sizeof(float)));

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), reinterpret_cast<const void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), reinterpret_cast<const void*>(3 * sizeof(float)));

    m_tempVBO.bind();
    m_tempVBO.setUsagePattern(QOpenGLBuffer::DynamicDraw);
    m_tempVBO.allocate(m_temperatures.data(),
                       static_cast<int>(m_temperatures.size() * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(float), nullptr);

    m_ebo.bind();
    m_ebo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_ebo.allocate(m_indices.data(),
                   static_cast<int>(m_indices.size() * sizeof(unsigned int)));

    m_indexCount = static_cast<int>(m_indices.size());
}

// =========================================================
// 颜色 LUT 纹理
// =========================================================

void GLWidget::createColorLUT() {
    const int N = 256;
    std::vector<unsigned char> lut(static_cast<size_t>(N * 3));
    for (int i = 0; i < N; i++) {
        const QVector3D c = heatmapColor(static_cast<float>(i) / (N - 1));
        lut[i*3+0] = static_cast<unsigned char>(c.x() * 255.0f + 0.5f);
        lut[i*3+1] = static_cast<unsigned char>(c.y() * 255.0f + 0.5f);
        lut[i*3+2] = static_cast<unsigned char>(c.z() * 255.0f + 0.5f);
    }
    m_colorLUT = new QOpenGLTexture(QOpenGLTexture::Target1D);
    m_colorLUT->setSize(N);
    m_colorLUT->setFormat(QOpenGLTexture::RGB8_UNorm);
    m_colorLUT->allocateStorage(QOpenGLTexture::RGB, QOpenGLTexture::UInt8);
    m_colorLUT->setData(QOpenGLTexture::RGB, QOpenGLTexture::UInt8, lut.data());
    m_colorLUT->setMinificationFilter (QOpenGLTexture::Linear);
    m_colorLUT->setMagnificationFilter(QOpenGLTexture::Linear);
    m_colorLUT->setWrapMode(QOpenGLTexture::ClampToEdge);
}

// =========================================================
// 温度数据模拟（可配置参数）
// =========================================================

void GLWidget::updateTemperatureData() {
    const size_t n = m_vertexData.size();
    if (n == 0) return;
    m_temperatures.resize(n);

    float minT =  std::numeric_limits<float>::max();
    float maxT = -std::numeric_limits<float>::max();
    float sumT =  0.0f;

    for (size_t i = 0; i < n; i++) {
        const auto& v = m_vertexData[i];
        const float t = 50.0f
            + m_waveAmp1 * std::sin(m_time * 1.0f + v.px * 3.0f)
            + m_waveAmp2 * std::cos(m_time * 0.7f + v.py * 2.0f)
            + m_waveAmp3 * std::sin(m_time * 1.3f + v.pz * 2.5f);
        m_temperatures[i] = t;
        minT = std::min(minT, t);
        maxT = std::max(maxT, t);
        sumT += t;
    }
    m_currentMinTemp = minT;
    m_currentMaxTemp = maxT;
    m_currentAvgTemp = sumT / static_cast<float>(n);
}

// =========================================================
// 静态：热力图颜色映射
// =========================================================

QVector3D GLWidget::heatmapColor(float t) {
    t = qBound(0.0f, t, 1.0f);
    float r, g, b;
    if (t < 0.25f)      { float s=t/0.25f;          r=0; g=s;   b=1;   }
    else if (t < 0.5f)  { float s=(t-0.25f)/0.25f;  r=0; g=1;   b=1-s; }
    else if (t < 0.75f) { float s=(t-0.5f)/0.25f;   r=s; g=1;   b=0;   }
    else                { float s=(t-0.75f)/0.25f;   r=1; g=1-s; b=0;   }
    return {r, g, b};
}
