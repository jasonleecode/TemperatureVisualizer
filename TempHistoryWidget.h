#pragma once

// =========================================================
// TempHistoryWidget.h — 温度历史曲线图控件
//
// 滚动显示最近 N 秒的最低/最高/平均温度曲线，
// 支持逐条曲线的显示/隐藏切换。
// =========================================================

#include <QWidget>
#include <deque>

class QCheckBox;

class TempHistoryWidget : public QWidget {
    Q_OBJECT

public:
    explicit TempHistoryWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;

public slots:
    /**
     * @brief 追加一个数据点（由 GLWidget::temperatureRangeChanged 驱动）
     * @param minTemp  本帧最低温度
     * @param maxTemp  本帧最高温度
     * @param avgTemp  本帧平均温度
     */
    void addDataPoint(float minTemp, float maxTemp, float avgTemp);

    /** 清空历史数据 */
    void clearHistory();

protected:
    void paintEvent(QPaintEvent* event) override;

private slots:
    void onShowMinChanged(Qt::CheckState state);
    void onShowMaxChanged(Qt::CheckState state);
    void onShowAvgChanged(Qt::CheckState state);

private:
    // ---- 绘图辅助 ----
    void drawGrid(QPainter& p, const QRect& chart,
                  float yMin, float yMax) const;
    void drawCurve(QPainter& p, const QRect& chart,
                   float yMin, float yMax,
                   const std::deque<float>& data,
                   const QColor& color) const;
    void drawLegend(QPainter& p, const QRect& chart) const;
    void drawAxes(QPainter& p, const QRect& chart,
                  float yMin, float yMax) const;

    // ---- 数据存储 ----
    struct DataPoint {
        float minTemp;
        float maxTemp;
        float avgTemp;
    };

    std::deque<DataPoint> m_history; ///< 历史数据队列（最新在尾部）
    static constexpr int  MAX_POINTS = 300; ///< 保留最近 300 帧 ≈ 30 秒

    // ---- 可见性 ----
    bool m_showMin{true};
    bool m_showMax{true};
    bool m_showAvg{true};

    // ---- 复选框控件（嵌入本控件右上角）----
    QCheckBox* m_cbMin{nullptr};
    QCheckBox* m_cbMax{nullptr};
    QCheckBox* m_cbAvg{nullptr};
};
