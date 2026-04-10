#pragma once

// =========================================================
// GLWidget.h — OpenGL 渲染控件（扩展版）
//
// 新增内容（相比初始版本）：
//   - 可配置时间步长、三路波形幅值
//   - 线框渲染模式（glPolygonMode，需 OpenGL 3.3 Core）
//   - 球体分辨率动态切换（重建网格）
//   - 新信号：temperatureDataUpdated（完整温度数组，供 2D 热图使用）
//   - temperatureRangeChanged 增加 avgTemp 参数
//   - 重置视角槽
// =========================================================

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QOpenGLTexture>
#include <QMatrix4x4>
#include <QTimer>
#include <QVector>
#include <QPoint>

#include <vector>
#include <cmath>

#include "Shader.h"

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit GLWidget(QWidget* parent = nullptr);
    ~GLWidget() override;

    GLWidget(const GLWidget&)            = delete;
    GLWidget& operator=(const GLWidget&) = delete;

    // ---- 动画控制 ----
    void startAnimation();
    void pauseAnimation();
    void toggleAnimation();
    bool isRunning() const;

    // ---- 颜色映射范围（传给着色器）----
    void setTempDisplayMin(float value);
    void setTempDisplayMax(float value);

signals:
    /**
     * @brief 温度统计更新（100ms 一次）
     * @param minTemp  本帧最低顶点温度
     * @param maxTemp  本帧最高顶点温度
     * @param avgTemp  本帧平均顶点温度
     */
    void temperatureRangeChanged(float minTemp, float maxTemp, float avgTemp);

    /**
     * @brief 完整温度数组更新（供 2D 热图使用）
     * @param temps   每顶点温度值（索引 = ring * sectors + sector）
     * @param rings   当前球体纬线数
     * @param sectors 当前球体经线数
     */
    void temperatureDataUpdated(QVector<float> temps, int rings, int sectors);

public slots:
    // ---- 仿真参数（由 SimSettingsWidget 控制）----
    void setTimeStep(float step);           ///< 动画时间步长（典型范围 0.01~0.20）
    void setWaveAmp1(float amp);            ///< 波形1幅值（°C）
    void setWaveAmp2(float amp);            ///< 波形2幅值（°C）
    void setWaveAmp3(float amp);            ///< 波形3幅值（°C）
    void setWireframe(bool on);             ///< 线框模式开关
    void resetRotation();                   ///< 重置到默认视角
    void setSphereResolution(int rings, int sectors); ///< 重建球体网格

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL()   override;

    void mousePressEvent(QMouseEvent* event)  override;
    void mouseMoveEvent (QMouseEvent* event)  override;
    void wheelEvent     (QWheelEvent* event)  override;

private slots:
    void onTimerTimeout();

private:
    struct VertexData {
        float px, py, pz;
        float nx, ny, nz;
    };

    void generateSphere(int rings, int sectors);
    void setupBuffers();
    void createColorLUT();
    void updateTemperatureData();
    static QVector3D heatmapColor(float t);

    // ---- GPU 资源 ----
    Shader                   m_shader;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer            m_posNormVBO{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer            m_tempVBO   {QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer            m_ebo       {QOpenGLBuffer::IndexBuffer};
    QOpenGLTexture*          m_colorLUT  {nullptr};

    // ---- CPU 网格数据 ----
    std::vector<VertexData>   m_vertexData;
    std::vector<float>        m_temperatures;
    std::vector<unsigned int> m_indices;
    int                       m_indexCount{0};

    // ---- 相机 ----
    float  m_rotX    {20.0f};
    float  m_rotY    {-30.0f};
    float  m_distance{3.5f};
    float  m_aspectRatio{1.0f};
    QPoint m_lastMousePos;

    // ---- 动画 ----
    QTimer* m_timer {nullptr};
    float   m_time  {0.0f};

    // ---- 可配置仿真参数 ----
    float m_timeStep  {0.05f};  ///< 时间步长
    float m_waveAmp1  {25.0f};  ///< 波形1幅值
    float m_waveAmp2  {15.0f};  ///< 波形2幅值
    float m_waveAmp3  {10.0f};  ///< 波形3幅值
    bool  m_wireframe {false};  ///< 线框模式

    // ---- 球体参数 ----
    int m_sphereRings   {60};
    int m_sphereSectors {60};

    // ---- 着色器温度范围 ----
    float m_tempDisplayMin{20.0f};
    float m_tempDisplayMax{80.0f};

    // ---- 帧统计 ----
    float m_currentMinTemp{0.0f};
    float m_currentMaxTemp{100.0f};
    float m_currentAvgTemp{50.0f};

    bool m_initialized{false};
};
