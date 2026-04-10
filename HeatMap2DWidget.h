#pragma once

// =========================================================
// HeatMap2DWidget.h — 球面温度 2D UV 展开热图控件
//
// 将球体表面的温度数据展开为 2D 矩形图像显示：
//   X 轴 = 经度方向（sectors，0→360°）
//   Y 轴 = 纬度方向（rings，北极→南极）
// 使用 QImage 逐像素渲染，与 GLWidget 共享相同的色彩映射方案。
// =========================================================

#include <QWidget>
#include <QVector>
#include <QImage>

class HeatMap2DWidget : public QWidget {
    Q_OBJECT

public:
    explicit HeatMap2DWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;

public slots:
    /**
     * @brief 接收来自 GLWidget 的温度数组，触发重绘
     * @param temps   每顶点温度值（索引 = ring * sectors + sector）
     * @param rings   球体纬线数
     * @param sectors 球体经线数
     */
    void updateTemperatureData(const QVector<float>& temps, int rings, int sectors);

    /** 设置颜色映射范围（与 3D 视图保持一致） */
    void setTempRange(float minTemp, float maxTemp);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    /** 将 t∈[0,1] 映射为热力图颜色（蓝→青→绿→黄→红） */
    static QRgb mapColor(float t);

    /** 重新生成缓存的 QImage（仅在数据或尺寸变化时调用） */
    void rebuildImage();

    // --- 数据 ---
    QVector<float> m_temps;
    int   m_rings   {0};
    int   m_sectors {0};
    float m_tempMin {20.0f};
    float m_tempMax {80.0f};
    bool  m_dataDirty{true};

    // --- 渲染缓存 ---
    QImage m_cachedImage; ///< 缩放后用于显示的图像缓存
};
