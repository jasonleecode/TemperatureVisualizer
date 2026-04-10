#include "CarViewWidget.h"
#include "Shader.h"

#include <QFile>
#include <QTextStream>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QSizePolicy>
#include <QDebug>

#include <cmath>
#include <algorithm>
#include <limits>
#include <map>
#include <utility>

// =========================================================
// CarViewWidget.cpp — 车辆表面温度可视化（OBJ 模型 + IDW）
//
// 坐标系（OBJ 空间）：
//   X 轴：车辆纵向，正向为车头（约 ±2.84）
//   Y 轴：垂直方向，底部约 0，顶部约 1.8
//   Z 轴：横向，约 ±0.9
// =========================================================

// =========================================================
// 构造 / 析构
// =========================================================

CarViewWidget::CarViewWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setMinimumSize(550, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_timer = new QTimer(this);
    m_timer->setInterval(33); // ~30 fps
    connect(m_timer, &QTimer::timeout, this, &CarViewWidget::onTimer);

    buildHeatSources();
}

CarViewWidget::~CarViewWidget() {
    makeCurrent();
    if (m_vao)     glDeleteVertexArrays(1, &m_vao);
    if (m_vbo)     glDeleteBuffers(1, &m_vbo);
    if (m_tempVbo) glDeleteBuffers(1, &m_tempVbo);
    if (m_ibo)     glDeleteBuffers(1, &m_ibo);
    delete m_shader;
    doneCurrent();
}

// =========================================================
// 公共接口
// =========================================================

void CarViewWidget::setTempRange(float minT, float maxT) {
    m_tempMin = minT;
    m_tempMax = maxT;
    update();
}

void CarViewWidget::toggleAnimation() {
    m_running = !m_running;
    if (m_running) m_timer->start();
    else           m_timer->stop();
}

// =========================================================
// 热源定义（OBJ 坐标系）
//   baseTemp: 基础温度（°C），amp: 波动幅度，phase/freq: 正弦参数
// =========================================================

void CarViewWidget::buildHeatSources() {
    // 注意：OBJ 中 X 正向为车头，Y 为高度，Z 为横向
    m_heatSources = {
        // 前电机（引擎舱）—— 最热
        { {2.3f, 0.45f,  0.0f},  72.0f, 8.0f,  0.0f, 1.0f, 72.0f },
        // 后电机
        { {-2.2f, 0.40f,  0.0f}, 65.0f, 7.0f,  1.1f, 0.9f, 65.0f },
        // 前左制动器
        { {1.85f, 0.22f,  0.75f}, 62.0f, 12.0f, 0.5f, 1.3f, 62.0f },
        // 前右制动器
        { {1.85f, 0.22f, -0.75f}, 62.0f, 12.0f, 0.8f, 1.3f, 62.0f },
        // 后左制动器
        { {-1.85f, 0.22f, 0.75f}, 58.0f, 10.0f, 1.3f, 1.1f, 58.0f },
        // 后右制动器
        { {-1.85f, 0.22f,-0.75f}, 58.0f, 10.0f, 1.6f, 1.1f, 58.0f },
        // 电池组（车底中部）
        { {0.0f,   0.08f,  0.0f}, 48.0f,  5.0f, 2.0f, 0.7f, 48.0f },
        // 座舱电子设备
        { {0.4f,   0.95f,  0.0f}, 42.0f,  3.0f, 2.8f, 0.6f, 42.0f },
    };
}

// =========================================================
// OBJ 加载
//   面格式：f v/vt/vn v/vt/vn v/vt/vn（已验证全为三角面）
//   去重策略：以 (顶点索引, 法线索引) 为键，合并相同对
// =========================================================

bool CarViewWidget::loadOBJ(const QString& resourcePath) {
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "CarViewWidget: 无法打开" << resourcePath;
        return false;
    }

    std::vector<QVector3D> rawPos;
    std::vector<QVector3D> rawNorm;
    rawPos.reserve(10000);
    rawNorm.reserve(7000);

    // (v_idx, vn_idx) → 输出顶点索引
    std::map<std::pair<int,int>, unsigned int> vertMap;

    m_vertices.clear();
    m_indices.clear();
    m_vertices.reserve(15000);
    m_indices.reserve(25000);

    // ---- 解析 token "v/vt/vn" ----
    auto parseFaceToken = [](const QString& tok, int& vi, int& ni) {
        const int slash1 = tok.indexOf('/');
        const int slash2 = (slash1 >= 0) ? tok.indexOf('/', slash1 + 1) : -1;
        vi = tok.left(slash1 < 0 ? tok.size() : slash1).toInt() - 1;
        if (slash2 >= 0 && slash2 + 1 < tok.size())
            ni = tok.mid(slash2 + 1).toInt() - 1;
        else
            ni = -1;
    };

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.isEmpty() || line[0] == '#') continue;

        if (line.startsWith(QLatin1String("v "), Qt::CaseSensitive)) {
            const QStringList tok = line.split(' ', Qt::SkipEmptyParts);
            if (tok.size() >= 4)
                rawPos.emplace_back(tok[1].toFloat(), tok[2].toFloat(), tok[3].toFloat());
        } else if (line.startsWith(QLatin1String("vn "), Qt::CaseSensitive)) {
            const QStringList tok = line.split(' ', Qt::SkipEmptyParts);
            if (tok.size() >= 4)
                rawNorm.emplace_back(tok[1].toFloat(), tok[2].toFloat(), tok[3].toFloat());
        } else if (line.startsWith(QLatin1String("f "), Qt::CaseSensitive)) {
            const QStringList tok = line.split(' ', Qt::SkipEmptyParts);
            if (tok.size() < 4) continue; // 至少 3 个顶点

            // 扇形三角化（适用于三角面和多边形面）
            std::vector<unsigned int> faceVerts;
            faceVerts.reserve(static_cast<size_t>(tok.size() - 1));

            for (int i = 1; i < tok.size(); ++i) {
                int vi = 0, ni = -1;
                parseFaceToken(tok[i], vi, ni);

                // 处理 OBJ 负索引（相对引用）
                if (vi < 0) vi += static_cast<int>(rawPos.size());
                if (ni < 0 && ni != -1) ni += static_cast<int>(rawNorm.size());

                auto key = std::make_pair(vi, ni);
                auto it = vertMap.find(key);
                unsigned int idx;
                if (it != vertMap.end()) {
                    idx = it->second;
                } else {
                    idx = static_cast<unsigned int>(m_vertices.size());
                    vertMap[key] = idx;

                    QVector3D pos  = (vi >= 0 && vi < (int)rawPos.size())
                                     ? rawPos[static_cast<size_t>(vi)]
                                     : QVector3D();
                    QVector3D norm = (ni >= 0 && ni < (int)rawNorm.size())
                                     ? rawNorm[static_cast<size_t>(ni)]
                                     : QVector3D(0.0f, 1.0f, 0.0f);
                    m_vertices.push_back({pos, norm});
                }
                faceVerts.push_back(idx);
            }

            for (size_t i = 1; i + 1 < faceVerts.size(); ++i) {
                m_indices.push_back(faceVerts[0]);
                m_indices.push_back(faceVerts[i]);
                m_indices.push_back(faceVerts[i + 1]);
            }
        }
    }

    if (m_vertices.empty()) {
        qWarning() << "CarViewWidget: OBJ 解析后无有效顶点";
        return false;
    }

    m_indexCount = static_cast<int>(m_indices.size());

    // ---- 计算包围盒，求中心与缩放 ----
    QVector3D bmin( 1e9f,  1e9f,  1e9f);
    QVector3D bmax(-1e9f, -1e9f, -1e9f);
    for (const auto& v : m_vertices) {
        bmin.setX(std::min(bmin.x(), v.pos.x()));
        bmin.setY(std::min(bmin.y(), v.pos.y()));
        bmin.setZ(std::min(bmin.z(), v.pos.z()));
        bmax.setX(std::max(bmax.x(), v.pos.x()));
        bmax.setY(std::max(bmax.y(), v.pos.y()));
        bmax.setZ(std::max(bmax.z(), v.pos.z()));
    }
    m_modelCenter = (bmin + bmax) * 0.5f;
    const float maxDim = std::max({ bmax.x() - bmin.x(),
                                    bmax.y() - bmin.y(),
                                    bmax.z() - bmin.z() });
    m_modelScale = (maxDim > 1e-4f) ? (4.0f / maxDim) : 1.0f;

    m_temperatures.assign(m_vertices.size(), 45.0f);

    qDebug() << "CarViewWidget: 加载完成，顶点" << m_vertices.size()
             << "面" << m_indexCount / 3
             << "中心" << m_modelCenter
             << "缩放" << m_modelScale;
    return true;
}

// =========================================================
// IDW 插值（p = 2，在 OBJ 坐标系中计算）
// =========================================================

float CarViewWidget::idwTemperature(const QVector3D& pos) const {
    float wSum = 0.0f;
    float tSum = 0.0f;
    for (const auto& hs : m_heatSources) {
        const float d = (pos - hs.pos).length();
        if (d < 1e-4f) return hs.currentTemp;
        const float w = 1.0f / (d * d);
        wSum += w;
        tSum += w * hs.currentTemp;
    }
    return (wSum > 1e-9f) ? tSum / wSum : 45.0f;
}

// =========================================================
// 温度更新（动画帧）
// =========================================================

void CarViewWidget::updateTemperatures() {
    // 1. 更新各热源当前温度
    for (auto& hs : m_heatSources) {
        hs.currentTemp = hs.baseTemp + hs.amp * std::sin(hs.freq * m_time + hs.phase);
    }

    // 2. IDW 插值到每个顶点
    for (size_t i = 0; i < m_vertices.size(); ++i) {
        m_temperatures[i] = idwTemperature(m_vertices[i].pos);
    }
}

void CarViewWidget::uploadTemperatures() {
    glBindBuffer(GL_ARRAY_BUFFER, m_tempVbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(m_temperatures.size() * sizeof(float)),
                    m_temperatures.data());
}

// =========================================================
// MVP 矩阵
//   model: 旋转 → 缩放 → 平移到中心（OBJ 空间居中）
//   view:  沿 -Z 退后
// =========================================================

QMatrix4x4 CarViewWidget::modelMatrix() const {
    QMatrix4x4 m;
    m.rotate(m_rotX, 1.0f, 0.0f, 0.0f);
    m.rotate(m_rotY, 0.0f, 1.0f, 0.0f);
    m.scale(m_modelScale * m_zoom);
    m.translate(-m_modelCenter);
    return m;
}

QMatrix4x4 CarViewWidget::mvpMatrix() const {
    QMatrix4x4 view;
    view.translate(0.0f, 0.0f, -7.0f);
    return m_proj * view * modelMatrix();
}

// =========================================================
// OpenGL 初始化
// =========================================================

void CarViewWidget::initializeGL() {
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.07f, 0.10f, 1.0f);

    // 复用船体着色器（顶点布局完全相同）
    m_shader = new Shader();
    m_shader->load(":/shaders/ship_vertex.glsl",
                   ":/shaders/ship_fragment.glsl");

    if (!m_shader->isLinked())
        qWarning() << "CarViewWidget shader error:" << m_shader->log();

    // 加载 OBJ
    m_loaded = loadOBJ(":/3dmodel/n2_tesla_cybertruck_2024.obj");
    if (!m_loaded) return;

    // ---- 创建 VAO / VBO ----
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_tempVbo);
    glGenBuffers(1, &m_ibo);

    glBindVertexArray(m_vao);

    // 位置 + 法线（interleaved, static）
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_vertices.size() * sizeof(Vertex)),
                 m_vertices.data(), GL_STATIC_DRAW);

    // location 0: position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(0));
    // location 1: normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(sizeof(QVector3D)));

    // 温度 VBO（dynamic, location 2）
    glBindBuffer(GL_ARRAY_BUFFER, m_tempVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_temperatures.size() * sizeof(float)),
                 m_temperatures.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(float),
                          reinterpret_cast<void*>(0));

    // 索引缓冲
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_indices.size() * sizeof(unsigned int)),
                 m_indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    // 初始温度
    updateTemperatures();
    uploadTemperatures();

    m_timer->start();
}

void CarViewWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, static_cast<float>(w) / std::max(h, 1), 0.1f, 200.0f);
}

// =========================================================
// 绘制
// =========================================================

void CarViewWidget::paintGL() {
    if (m_tempDirty && m_loaded) {
        uploadTemperatures();
        m_tempDirty = false;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_loaded || !m_shader || !m_shader->isLinked()) return;

    const QMatrix4x4 mvp   = mvpMatrix();
    const QMatrix4x4 model = modelMatrix();

    // 相机世界坐标（view 矩阵只有 -Z 平移，相机在 +Z 轴）
    const QVector3D camPos(0.0f, 0.0f, 7.0f);

    m_shader->bind();
    m_shader->setMat4 ("uMVP",         mvp);
    m_shader->setMat4 ("uModelMatrix", model);
    m_shader->setFloat("uTempMin",     m_tempMin);
    m_shader->setFloat("uTempMax",     m_tempMax);
    m_shader->setVec3 ("uLightDir",    QVector3D(0.5f, 1.0f, 0.7f).normalized());
    m_shader->setVec3 ("uCameraPos",   camPos);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);

    m_shader->release();
}

// =========================================================
// 定时器槽
// =========================================================

void CarViewWidget::onTimer() {
    m_time += m_timeStep;

    if (m_loaded) {
        updateTemperatures();
        m_tempDirty = true;

        // 统计顶点温度
        float minT =  std::numeric_limits<float>::max();
        float maxT = -std::numeric_limits<float>::max();
        double sumT = 0.0;
        for (float t : m_temperatures) {
            minT = std::min(minT, t);
            maxT = std::max(maxT, t);
            sumT += t;
        }
        const float avgT = m_temperatures.empty()
                           ? 0.0f
                           : static_cast<float>(sumT / m_temperatures.size());
        emit statsChanged(minT, maxT, avgT);
    }

    update();
}

// =========================================================
// 鼠标 / 滚轮交互
// =========================================================

void CarViewWidget::mousePressEvent(QMouseEvent* e) {
    m_lastMousePos = e->pos();
}

void CarViewWidget::mouseMoveEvent(QMouseEvent* e) {
    const QPoint delta = e->pos() - m_lastMousePos;
    m_lastMousePos = e->pos();

    if (e->buttons() & Qt::LeftButton) {
        m_rotX += static_cast<float>(delta.y()) * 0.5f;
        m_rotY += static_cast<float>(delta.x()) * 0.5f;
        // 限制俯仰角，避免翻转
        m_rotX = std::clamp(m_rotX, -89.0f, 89.0f);
        update();
    }
}

void CarViewWidget::wheelEvent(QWheelEvent* e) {
    const float delta = static_cast<float>(e->angleDelta().y()) / 120.0f;
    m_zoom = std::clamp(m_zoom * std::pow(1.12f, delta), 0.2f, 5.0f);
    update();
}
