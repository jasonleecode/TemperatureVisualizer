#include "ShipViewWidget.h"
#include "Shader.h"

#include <QMouseEvent>
#include <QWheelEvent>
#include <QOpenGLContext>
#include <QSizePolicy>

#include <cmath>
#include <algorithm>
#include <limits>

// =========================================================
// ShipViewWidget.cpp — 船体温度可视化（长方体 + IDW 插值）
// =========================================================

// ---- 船体尺寸（OpenGL 单位）----
static constexpr float SHIP_L = 4.0f;   // 长（X 方向）
static constexpr float SHIP_W = 1.2f;   // 宽（Z 方向）
static constexpr float SHIP_H = 0.8f;   // 高（Y 方向）

// ---- 每面细分数量 ----
static constexpr int SUB = 20;

// =========================================================
// 构造 / 析构
// =========================================================

ShipViewWidget::ShipViewWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setMinimumSize(550, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_timer = new QTimer(this);
    m_timer->setInterval(33); // ~30 fps
    connect(m_timer, &QTimer::timeout, this, &ShipViewWidget::onTimer);
    // timer 在 initializeGL() 之后才启动，避免 GL 未就绪时访问 VBO

    buildSensorData();
}

ShipViewWidget::~ShipViewWidget() {
    makeCurrent();
    if (m_vao)       glDeleteVertexArrays(1, &m_vao);
    if (m_vbo)       glDeleteBuffers(1, &m_vbo);
    if (m_tempVbo)   glDeleteBuffers(1, &m_tempVbo);
    if (m_ibo)       glDeleteBuffers(1, &m_ibo);
    if (m_markerVao) glDeleteVertexArrays(1, &m_markerVao);
    if (m_markerVbo) glDeleteBuffers(1, &m_markerVbo);
    delete m_shipShader;
    delete m_markerShader;
    doneCurrent();
}

// =========================================================
// 公共接口
// =========================================================

void ShipViewWidget::setTempRange(float minT, float maxT) {
    m_tempMin = minT;
    m_tempMax = maxT;
    update();
}

void ShipViewWidget::toggleAnimation() {
    m_running = !m_running;
    if (m_running) m_timer->start();
    else           m_timer->stop();
}

// =========================================================
// 传感器数据初始化
// =========================================================

void ShipViewWidget::buildSensorData() {
    m_sensors.resize(SENSOR_COUNT);

    const float deckY  = SHIP_H * 0.5f;
    const float portZ  = -SHIP_W * 0.5f;
    const float starZ  = +SHIP_W * 0.5f;

    const float phases[10] = {0.0f, 0.7f, 1.4f, 2.1f, 2.8f,
                               3.5f, 4.2f, 4.9f, 5.6f, 6.3f};
    const float freqs[10]  = {1.0f, 1.3f, 0.8f, 1.5f, 1.1f,
                               0.9f, 1.2f, 1.4f, 0.7f, 1.6f};

    for (int i = 0; i < 10; ++i) {
        float x = -SHIP_L * 0.5f + (SHIP_L / 9.0f) * static_cast<float>(i);

        // 左舷（port side）：偏热（模拟发动机侧）
        m_sensors[i].pos      = QVector3D(x, deckY, portZ);
        m_sensors[i].baseTemp = 55.0f + 10.0f * std::sin(static_cast<float>(i) * 0.5f);
        m_sensors[i].amp      = 8.0f + 4.0f * static_cast<float>(i % 3);
        m_sensors[i].phase    = phases[i];
        m_sensors[i].freq     = freqs[i];
        m_sensors[i].temp     = m_sensors[i].baseTemp;

        // 右舷（starboard）：偏凉
        m_sensors[10 + i].pos      = QVector3D(x, deckY, starZ);
        m_sensors[10 + i].baseTemp = 35.0f + 8.0f * std::cos(static_cast<float>(i) * 0.5f);
        m_sensors[10 + i].amp      = 6.0f + 3.0f * static_cast<float>(i % 4);
        m_sensors[10 + i].phase    = phases[i] + 1.0f;
        m_sensors[10 + i].freq     = freqs[i] * 0.9f;
        m_sensors[10 + i].temp     = m_sensors[10 + i].baseTemp;
    }
}

// =========================================================
// OpenGL 初始化
// =========================================================

void ShipViewWidget::initializeGL() {
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glClearColor(0.05f, 0.07f, 0.10f, 1.0f);

    m_shipShader = new Shader();
    m_shipShader->load(":/shaders/ship_vertex.glsl",
                       ":/shaders/ship_fragment.glsl");

    m_markerShader = new Shader();
    m_markerShader->load(":/shaders/marker_vertex.glsl",
                         ":/shaders/marker_fragment.glsl");

    buildShipMesh();
    buildMarkerBuffers();

    updateSensorTemperatures();
    computeVertexTemperatures();
    uploadVertexTemperatures();

    // GL 就绪后才启动动画 timer
    m_timer->start();
}

void ShipViewWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, static_cast<float>(w) / std::max(h, 1), 0.1f, 100.0f);
}

// =========================================================
// 构建长方体网格（6 面，每面 SUB×SUB 细分）
// =========================================================

void ShipViewWidget::buildShipMesh() {
    m_vertices.clear();
    m_indices.clear();

    struct FaceDef {
        QVector3D normal;
        QVector3D origin;
        QVector3D uDir;
        QVector3D vDir;
        float     uLen;
        float     vLen;
    };

    const float hL = SHIP_L * 0.5f;
    const float hW = SHIP_W * 0.5f;
    const float hH = SHIP_H * 0.5f;

    const std::vector<FaceDef> faces = {
        // 顶面（+Y）
        {{ 0,1,0}, {-hL, hH,-hW}, {1,0,0}, {0,0,1}, SHIP_L, SHIP_W},
        // 底面（-Y）
        {{ 0,-1,0}, {-hL,-hH, hW}, {1,0,0}, {0,0,-1}, SHIP_L, SHIP_W},
        // 前面（+X）
        {{ 1,0,0}, { hL,-hH,-hW}, {0,0,1}, {0,1,0}, SHIP_W, SHIP_H},
        // 后面（-X）
        {{-1,0,0}, {-hL,-hH, hW}, {0,0,-1}, {0,1,0}, SHIP_W, SHIP_H},
        // 左舷（-Z）
        {{ 0,0,-1}, { hL,-hH,-hW}, {-1,0,0}, {0,1,0}, SHIP_L, SHIP_H},
        // 右舷（+Z）
        {{ 0,0, 1}, {-hL,-hH, hW}, { 1,0,0}, {0,1,0}, SHIP_L, SHIP_H},
    };

    for (const auto& f : faces) {
        const unsigned baseIdx = static_cast<unsigned>(m_vertices.size());

        for (int row = 0; row <= SUB; ++row) {
            for (int col = 0; col <= SUB; ++col) {
                float u = static_cast<float>(col) / SUB;
                float v = static_cast<float>(row) / SUB;
                QVector3D pos = f.origin
                              + f.uDir * (u * f.uLen)
                              + f.vDir * (v * f.vLen);
                m_vertices.push_back({pos, f.normal});
            }
        }

        const int stride = SUB + 1;
        for (int row = 0; row < SUB; ++row) {
            for (int col = 0; col < SUB; ++col) {
                unsigned tl = baseIdx + static_cast<unsigned>(row * stride + col);
                unsigned tr = tl + 1;
                unsigned bl = tl + static_cast<unsigned>(stride);
                unsigned br = bl + 1;
                m_indices.insert(m_indices.end(), {tl, bl, br, tl, br, tr});
            }
        }
    }

    m_indexCount = static_cast<int>(m_indices.size());
    m_vertTemps.assign(m_vertices.size(), 50.0f);

    // ---- 上传 VBO ----
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_tempVbo);
    glGenBuffers(1, &m_ibo);

    glBindVertexArray(m_vao);

    // 位置 + 法线（interleaved: 6 floats per vertex）
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_vertices.size() * sizeof(Vertex)),
                 m_vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(sizeof(QVector3D)));

    // 温度 VBO（location 2）
    glBindBuffer(GL_ARRAY_BUFFER, m_tempVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_vertTemps.size() * sizeof(float)),
                 m_vertTemps.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(float),
                          reinterpret_cast<void*>(0));

    // 索引缓冲
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_indices.size() * sizeof(unsigned)),
                 m_indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
}

// =========================================================
// 传感器标记点缓冲
// =========================================================

void ShipViewWidget::buildMarkerBuffers() {
    glGenVertexArrays(1, &m_markerVao);
    glGenBuffers(1, &m_markerVbo);

    glBindVertexArray(m_markerVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_markerVbo);

    // 每传感器 4 floats: x y z temperature
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(SENSOR_COUNT * 4 * sizeof(float)),
                 nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0); // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1); // temperature
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    glBindVertexArray(0);
}

// =========================================================
// 仿真：温度随时间波动
// =========================================================

void ShipViewWidget::updateSensorTemperatures() {
    for (auto& s : m_sensors) {
        s.temp = s.baseTemp + s.amp * std::sin(s.freq * m_time + s.phase);
    }
}

// =========================================================
// IDW 插值
// =========================================================

float ShipViewWidget::idwInterpolate(const QVector3D& pos) const {
    float wSum = 0.0f;
    float tSum = 0.0f;
    for (const auto& s : m_sensors) {
        float d = (pos - s.pos).length();
        if (d < 1e-4f) return s.temp;
        float w = 1.0f / (d * d); // p=2
        wSum += w;
        tSum += w * s.temp;
    }
    return (wSum > 1e-9f) ? tSum / wSum : 50.0f;
}

void ShipViewWidget::computeVertexTemperatures() {
    for (size_t i = 0; i < m_vertices.size(); ++i) {
        m_vertTemps[i] = idwInterpolate(m_vertices[i].pos);
    }
}

void ShipViewWidget::uploadVertexTemperatures() {
    glBindBuffer(GL_ARRAY_BUFFER, m_tempVbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(m_vertTemps.size() * sizeof(float)),
                    m_vertTemps.data());

    // 传感器标记点数据
    std::vector<float> markerData;
    markerData.reserve(SENSOR_COUNT * 4);
    for (const auto& s : m_sensors) {
        markerData.push_back(s.pos.x());
        markerData.push_back(s.pos.y());
        markerData.push_back(s.pos.z());
        markerData.push_back(s.temp);
    }
    glBindBuffer(GL_ARRAY_BUFFER, m_markerVbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(markerData.size() * sizeof(float)),
                    markerData.data());
}

// =========================================================
// MVP 矩阵
// =========================================================

QMatrix4x4 ShipViewWidget::mvpMatrix() const {
    QMatrix4x4 view, model;
    view.translate(0, 0, -6.0f * m_zoom);
    model.rotate(m_rotX, 1, 0, 0);
    model.rotate(m_rotY, 0, 1, 0);
    return m_proj * view * model;
}

QMatrix4x4 ShipViewWidget::modelMatrix() const {
    QMatrix4x4 model;
    model.rotate(m_rotX, 1, 0, 0);
    model.rotate(m_rotY, 0, 1, 0);
    return model;
}

// =========================================================
// 绘制
// =========================================================

void ShipViewWidget::paintGL() {
    // 上传 CPU 端已更新的温度数据到 GPU
    if (m_tempDirty) {
        uploadVertexTemperatures();
        m_tempDirty = false;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const QMatrix4x4 mvp   = mvpMatrix();
    const QMatrix4x4 model = modelMatrix();

    // 相机位置（视图空间原点→世界空间）
    QMatrix4x4 view;
    view.translate(0, 0, -6.0f * m_zoom);
    QVector3D camPos = view.inverted().map(QVector3D(0, 0, 0));

    // ---- 绘制船体 ----
    if (m_shipShader && m_shipShader->isLinked()) {
        m_shipShader->bind();
        m_shipShader->setMat4("uMVP",         mvp);
        m_shipShader->setMat4("uModelMatrix", model);
        m_shipShader->setFloat("uTempMin",    m_tempMin);
        m_shipShader->setFloat("uTempMax",    m_tempMax);
        m_shipShader->setVec3("uLightDir",    QVector3D(0.6f, 1.0f, 0.8f).normalized());
        m_shipShader->setVec3("uCameraPos",   camPos);

        glBindVertexArray(m_vao);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
        m_shipShader->release();
    }

    // ---- 绘制传感器标记点 ----
    if (m_markerShader && m_markerShader->isLinked()) {
        m_markerShader->bind();
        m_markerShader->setMat4("uMVP",      mvp);
        m_markerShader->setFloat("uPointSize", 18.0f);
        m_markerShader->setFloat("uTempMin",   m_tempMin);
        m_markerShader->setFloat("uTempMax",   m_tempMax);

        glBindVertexArray(m_markerVao);
        glDrawArrays(GL_POINTS, 0, SENSOR_COUNT);
        glBindVertexArray(0);
        m_markerShader->release();
    }
}

// =========================================================
// 定时器槽
// =========================================================

void ShipViewWidget::onTimer() {
    m_time += m_timeStep;

    updateSensorTemperatures();
    computeVertexTemperatures();
    m_tempDirty = true;  // 标记 CPU 数据已更新，由 paintGL() 上传 GPU

    // 统计并发出信号
    float minT =  std::numeric_limits<float>::max();
    float maxT = -std::numeric_limits<float>::max();
    float sumT = 0.0f;
    for (const auto& s : m_sensors) {
        minT = std::min(minT, s.temp);
        maxT = std::max(maxT, s.temp);
        sumT += s.temp;
    }
    emit sensorStatsChanged(minT, maxT,
                            sumT / static_cast<float>(SENSOR_COUNT));
    update();
}

// =========================================================
// 鼠标交互
// =========================================================

void ShipViewWidget::mousePressEvent(QMouseEvent* e) {
    m_lastMousePos = e->pos();
}

void ShipViewWidget::mouseMoveEvent(QMouseEvent* e) {
    const QPoint delta = e->pos() - m_lastMousePos;
    m_lastMousePos = e->pos();
    if (e->buttons() & Qt::LeftButton) {
        m_rotY += static_cast<float>(delta.x()) * 0.5f;
        m_rotX += static_cast<float>(delta.y()) * 0.5f;
        m_rotX  = std::clamp(m_rotX, -89.0f, 89.0f);
        update();
    }
}

void ShipViewWidget::wheelEvent(QWheelEvent* e) {
    m_zoom -= static_cast<float>(e->angleDelta().y()) * 0.001f;
    m_zoom  = std::clamp(m_zoom, 0.3f, 4.0f);
    update();
}
