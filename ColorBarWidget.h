#pragma once

// =========================================================
// ColorBarWidget.h — 温度色标控件
//
// 在界面右侧绘制颜色渐变条和温度刻度标签，
// 直观地展示温度值与颜色的对应关系。
// 颜色映射：蓝(低温) → 青 → 绿 → 黄 → 红(高温)
// =========================================================

#include <QWidget>

class ColorBarWidget : public QWidget {
    Q_OBJECT

public:
    explicit ColorBarWidget(QWidget* parent = nullptr);

    QSize sizeHint()        const override;
    QSize minimumSizeHint() const override;

public slots:
    /**
     * @brief 更新显示的温度范围
     * @param minTemp 最低温度（°C），对应蓝色
     * @param maxTemp 最高温度（°C），对应红色
     */
    void setTempRange(float minTemp, float maxTemp);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    /**
     * @brief 将归一化值 t∈[0,1] 映射为颜色
     *        0 → 蓝色，0.25 → 青色，0.5 → 绿色，0.75 → 黄色，1 → 红色
     */
    QColor mapColor(float t) const;

    float m_minTemp{0.0f};   // 当前显示的最低温度
    float m_maxTemp{100.0f}; // 当前显示的最高温度
};
