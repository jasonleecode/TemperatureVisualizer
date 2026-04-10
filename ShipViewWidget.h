#pragma once

// =========================================================
// ShipViewWidget.h — 船体温度可视化控件（Tab 4）
//
// 功能：
//   - 渲染一个长方体（代替轮船模型）
//   - 左舷/右舷各 10 个虚拟温度传感器
//   - 使用 IDW（反距离加权）插值，将传感器温度映射到
//     长方体表面每个顶点
//   - 传感器位置用发光圆点（点精灵）标注
//   - 支持鼠标拖拽旋转、滚轮缩放
//   - 独立动画定时器，温度随时间正弦波动
// =========================================================

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <QVector3D>
#include <QTimer>
#include <vector>

class Shader;

class ShipViewWidget
    : public QOpenGLWidget
    , protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit ShipViewWidget(QWidget* parent = nullptr);
    ~ShipViewWidget() override;

    // ---- 外部控制 ----
    void setTempRange(float minT, float maxT);
    void toggleAnimation();
    bool isRunning() const { return m_running; }

signals:
    /// 每帧发送传感器温度统计（min/max/avg）
    void sensorStatsChanged(float minTemp, float maxTemp, float avgTemp);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;

private slots:
    void onTimer();

private:
    // ---- 初始化辅助 ----
    void buildShipMesh();        ///< 构建长方体顶点/法线/温度权重
    void buildSensorData();      ///< 初始化传感器位置
    void buildMarkerBuffers();   ///< 传感器标记点 VBO

    // ---- 渲染辅助 ----
    void updateSensorTemperatures();   ///< 更新传感器温度（仿真）
    void computeVertexTemperatures();  ///< IDW 插值→顶点温度
    void uploadVertexTemperatures();   ///< 上传温度到 GPU

    // ---- IDW ----
    float idwInterpolate(const QVector3D& pos) const;

    // ---- MVP ----
    QMatrix4x4 mvpMatrix()   const;
    QMatrix4x4 modelMatrix() const;

    // =========================================================
    // 传感器结构体
    // =========================================================
    struct Sensor {
        QVector3D pos;      ///< 3D 位置（船体坐标系）
        float     temp;     ///< 当前温度
        float     phase;    ///< 仿真用随机相位
        float     freq;     ///< 仿真用频率
        float     baseTemp; ///< 基础温度
        float     amp;      ///< 波动幅度
    };

    // =========================================================
    // OpenGL 资源
    // =========================================================
    Shader* m_shipShader   {nullptr};
    Shader* m_markerShader {nullptr};

    GLuint m_vao      {0};
    GLuint m_vbo      {0};   ///< 位置 + 法线
    GLuint m_tempVbo  {0};   ///< 顶点温度（动态更新）
    GLuint m_ibo      {0};   ///< 索引

    GLuint m_markerVao {0};
    GLuint m_markerVbo {0};  ///< 传感器位置 + 温度

    // =========================================================
    // 几何数据
    // =========================================================
    std::vector<float>    m_positions;   ///< 每顶点 xyz（interleaved with normals）
    std::vector<float>    m_vertTemps;   ///< 每顶点温度（IDW 结果）
    std::vector<unsigned> m_indices;
    int m_indexCount {0};

    struct Vertex {
        QVector3D pos;
        QVector3D normal;
    };
    std::vector<Vertex> m_vertices;

    // =========================================================
    // 传感器数据
    // =========================================================
    std::vector<Sensor> m_sensors;
    static constexpr int SENSOR_COUNT = 20; ///< 左 10 + 右 10

    // =========================================================
    // 渲染参数
    // =========================================================
    float m_tempMin {20.0f};
    float m_tempMax {80.0f};

    // =========================================================
    // 变换状态
    // =========================================================
    float m_rotX    {20.0f};
    float m_rotY    {-30.0f};
    float m_zoom    {1.0f};
    QPoint m_lastMousePos;

    QMatrix4x4 m_proj;

    // =========================================================
    // 动画
    // =========================================================
    QTimer* m_timer       {nullptr};
    bool    m_running     {true};
    float   m_time        {0.0f};
    float   m_timeStep    {0.03f};
    bool    m_tempDirty   {false};  ///< CPU 温度已更新，待上传 GPU
};
