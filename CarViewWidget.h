#pragma once

// =========================================================
// CarViewWidget.h — 车辆表面温度可视化控件
//
// 功能：
//   - 从 Qt 资源加载 OBJ 格式 3D 车辆模型
//   - 在模型表面用逐顶点 IDW 插值显示温度热图
//   - 8 个虚拟热源（前/后电机、四轮刹车、电池、座舱）
//   - 温度随时间正弦波动，模拟实际驾驶状态
//   - 鼠标拖拽旋转、滚轮缩放
//   - 复用 ship_vertex/fragment 着色器（相同顶点布局）
// =========================================================

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <QVector3D>
#include <QTimer>
#include <vector>

class Shader;

class CarViewWidget
    : public QOpenGLWidget
    , protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit CarViewWidget(QWidget* parent = nullptr);
    ~CarViewWidget() override;

    void setTempRange(float minT, float maxT);
    void toggleAnimation();
    bool isRunning() const { return m_running; }

signals:
    /// 每帧发送顶点温度统计（min/max/avg）
    void statsChanged(float minTemp, float maxTemp, float avgTemp);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e)  override;
    void wheelEvent(QWheelEvent* e)      override;

private slots:
    void onTimer();

private:
    // ---- OBJ 加载 ----
    bool loadOBJ(const QString& resourcePath);

    // ---- 热源与温度计算 ----
    void  buildHeatSources();
    void  updateTemperatures();
    void  uploadTemperatures();
    float idwTemperature(const QVector3D& pos) const;

    // ---- MVP ----
    QMatrix4x4 mvpMatrix()   const;
    QMatrix4x4 modelMatrix() const;

    // =========================================================
    // 热源结构
    // =========================================================
    struct HeatSource {
        QVector3D pos;         ///< OBJ 坐标系下的位置
        float     baseTemp;    ///< 基础温度（°C）
        float     amp;         ///< 波动幅度
        float     phase;       ///< 初始相位
        float     freq;        ///< 振荡频率
        float     currentTemp; ///< 当前温度（动态更新）
    };

    // =========================================================
    // 顶点结构（position + normal，interleaved）
    // =========================================================
    struct Vertex {
        QVector3D pos;
        QVector3D normal;
    };

    // =========================================================
    // OpenGL 资源
    // =========================================================
    Shader* m_shader  {nullptr};

    GLuint m_vao     {0};
    GLuint m_vbo     {0};   ///< 位置 + 法线（static）
    GLuint m_tempVbo {0};   ///< 顶点温度（dynamic）
    GLuint m_ibo     {0};   ///< 索引

    // =========================================================
    // CPU 几何数据
    // =========================================================
    std::vector<Vertex>       m_vertices;
    std::vector<float>        m_temperatures;
    std::vector<unsigned int> m_indices;
    int m_indexCount {0};

    // =========================================================
    // 模型变换参数（加载后计算）
    // =========================================================
    QVector3D m_modelCenter;       ///< 模型包围盒中心（OBJ 空间）
    float     m_modelScale {1.0f}; ///< 缩放到约 4 单位的比例

    // =========================================================
    // 热源
    // =========================================================
    std::vector<HeatSource> m_heatSources;

    // =========================================================
    // 渲染参数
    // =========================================================
    float m_tempMin {20.0f};
    float m_tempMax {90.0f};

    // =========================================================
    // 相机状态
    // =========================================================
    float  m_rotX {20.0f};
    float  m_rotY {-35.0f};
    float  m_zoom {1.0f};
    QPoint m_lastMousePos;
    QMatrix4x4 m_proj;

    // =========================================================
    // 动画
    // =========================================================
    QTimer* m_timer    {nullptr};
    bool    m_running  {true};
    float   m_time     {0.0f};
    float   m_timeStep {0.03f};
    bool    m_tempDirty{false};
    bool    m_loaded   {false};
};
