#include "TempHistoryWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QFont>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <limits>

// =========================================================
// TempHistoryWidget.cpp — 温度历史曲线图实现
// =========================================================

TempHistoryWidget::TempHistoryWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(400, 250);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet("background-color: #0d1117;");

    // ---- 复选框：控制各曲线可见性（固定在右上角）----
    m_cbMax = new QCheckBox("最高温度", this);
    m_cbAvg = new QCheckBox("平均温度", this);
    m_cbMin = new QCheckBox("最低温度", this);

    // 设置勾选框颜色与曲线颜色对应
    m_cbMax->setChecked(true);
    m_cbAvg->setChecked(true);
    m_cbMin->setChecked(true);

    const QString cbStyle =
        "QCheckBox { color: %1; font-size: 9pt; spacing: 4px; }"
        "QCheckBox::indicator { width: 12px; height: 12px; }"
        "QCheckBox::indicator:checked   { background: %1; border: 1px solid %1; border-radius: 2px; }"
        "QCheckBox::indicator:unchecked { background: transparent; border: 1px solid %1; border-radius: 2px; }";

    m_cbMax->setStyleSheet(cbStyle.arg("#FF6060"));
    m_cbAvg->setStyleSheet(cbStyle.arg("#50FF96"));
    m_cbMin->setStyleSheet(cbStyle.arg("#5096FF"));

    connect(m_cbMax, &QCheckBox::stateChanged, this, [this](int s){ onShowMaxChanged(Qt::CheckState(s)); });
    connect(m_cbAvg, &QCheckBox::stateChanged, this, [this](int s){ onShowAvgChanged(Qt::CheckState(s)); });
    connect(m_cbMin, &QCheckBox::stateChanged, this, [this](int s){ onShowMinChanged(Qt::CheckState(s)); });

    // 将复选框布局到右上角
    QWidget* cbContainer = new QWidget(this);
    cbContainer->setAttribute(Qt::WA_TranslucentBackground);
    QHBoxLayout* cbLayout = new QHBoxLayout(cbContainer);
    cbLayout->setContentsMargins(0, 0, 0, 0);
    cbLayout->setSpacing(12);
    cbLayout->addWidget(m_cbMax);
    cbLayout->addWidget(m_cbAvg);
    cbLayout->addWidget(m_cbMin);

    // 使用绝对定位（在 resizeEvent 中更新位置）
    cbContainer->adjustSize();
    cbContainer->move(width() - cbContainer->width() - 10, 8);
    cbContainer->show();

    // 保存引用用于 resize 更新
    m_cbMax->setParent(this);
    m_cbAvg->setParent(this);
    m_cbMin->setParent(this);

    // 直接布置三个 checkbox
    m_cbMax->move(10, 8);
    m_cbAvg->move(120, 8);
    m_cbMin->move(230, 8);
    m_cbMax->show();
    m_cbAvg->show();
    m_cbMin->show();
}

QSize TempHistoryWidget::sizeHint() const {
    return QSize(800, 350);
}

// =========================================================
// 数据更新
// =========================================================

void TempHistoryWidget::addDataPoint(float minTemp, float maxTemp, float avgTemp) {
    m_history.push_back({minTemp, maxTemp, avgTemp});
    if (static_cast<int>(m_history.size()) > MAX_POINTS) {
        m_history.pop_front();
    }
    update();
}

void TempHistoryWidget::clearHistory() {
    m_history.clear();
    update();
}

// =========================================================
// 复选框槽
// =========================================================

void TempHistoryWidget::onShowMinChanged(Qt::CheckState state) {
    m_showMin = (state == Qt::Checked);
    update();
}

void TempHistoryWidget::onShowMaxChanged(Qt::CheckState state) {
    m_showMax = (state == Qt::Checked);
    update();
}

void TempHistoryWidget::onShowAvgChanged(Qt::CheckState state) {
    m_showAvg = (state == Qt::Checked);
    update();
}

// =========================================================
// 绘制事件
// =========================================================

void TempHistoryWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 背景
    p.fillRect(rect(), QColor(13, 17, 23));

    // ---- 图表布局参数 ----
    const int marginL = 62;  // Y 轴标签
    const int marginR = 20;
    const int marginT = 38;  // 标题 + 复选框
    const int marginB = 42;  // X 轴标签

    QRect chart(marginL, marginT,
                width()  - marginL - marginR,
                height() - marginT - marginB);

    if (chart.width() <= 0 || chart.height() <= 0) return;

    // ---- 无数据提示 ----
    if (m_history.size() < 2) {
        p.setPen(QColor(100, 110, 125));
        p.setFont(QFont("Arial", 14));
        p.drawText(chart, Qt::AlignCenter, "等待数据...\n（动画运行时自动记录）");
        // 标题仍绘制
        p.setPen(QColor(200, 205, 215));
        p.setFont(QFont("Arial", 11, QFont::Bold));
        p.drawText(0, 4, width(), marginT - 4, Qt::AlignCenter,
                   "温度历史曲线（最近 30 秒）");
        return;
    }

    // ---- 计算 Y 轴范围 ----
    float yMin =  std::numeric_limits<float>::max();
    float yMax = -std::numeric_limits<float>::max();
    for (const auto& pt : m_history) {
        yMin = std::min({yMin, pt.minTemp, pt.avgTemp});
        yMax = std::max({yMax, pt.maxTemp, pt.avgTemp});
    }
    const float pad = (yMax - yMin) * 0.12f + 1.0f;
    yMin -= pad;
    yMax += pad;

    // ---- 绘制网格和坐标轴 ----
    drawGrid(p, chart, yMin, yMax);
    drawAxes(p, chart, yMin, yMax);

    // ---- 绘制曲线 ----
    if (m_showMax) {
        std::deque<float> maxData;
        for (const auto& pt : m_history) maxData.push_back(pt.maxTemp);
        drawCurve(p, chart, yMin, yMax, maxData, QColor(255, 96, 96));
    }
    if (m_showAvg) {
        std::deque<float> avgData;
        for (const auto& pt : m_history) avgData.push_back(pt.avgTemp);
        drawCurve(p, chart, yMin, yMax, avgData, QColor(80, 255, 150));
    }
    if (m_showMin) {
        std::deque<float> minData;
        for (const auto& pt : m_history) minData.push_back(pt.minTemp);
        drawCurve(p, chart, yMin, yMax, minData, QColor(80, 150, 255));
    }

    // ---- 图表边框 ----
    p.setPen(QPen(QColor(60, 68, 80), 1));
    p.drawRect(chart);

    // ---- 标题 ----
    p.setPen(QColor(200, 205, 215));
    p.setFont(QFont("Arial", 11, QFont::Bold));
    p.drawText(0, 4, width(), marginT - 4, Qt::AlignCenter,
               "温度历史曲线（最近 30 秒）");

    // ---- 右下角最新值标注 ----
    if (!m_history.empty()) {
        const auto& last = m_history.back();
        p.setFont(QFont("Courier New", 8));
        const QString info = QString("最新  最低:%1°  最高:%2°  均值:%3°")
            .arg(last.minTemp, 5, 'f', 1)
            .arg(last.maxTemp, 5, 'f', 1)
            .arg(last.avgTemp, 5, 'f', 1);
        p.setPen(QColor(130, 140, 155));
        p.drawText(chart.left(), chart.bottom() + 22,
                   chart.width(), 18, Qt::AlignCenter, info);
    }
}

// =========================================================
// 辅助绘制：网格
// =========================================================
void TempHistoryWidget::drawGrid(QPainter& p, const QRect& chart,
                                  float yMin, float yMax) const {
    Q_UNUSED(yMin) Q_UNUSED(yMax)
    const int gridRows = 5;
    const int gridCols = 6;

    p.setPen(QPen(QColor(30, 38, 50), 1, Qt::SolidLine));

    // 水平网格线
    for (int i = 0; i <= gridRows; i++) {
        const int y = chart.top() +
            static_cast<int>(static_cast<float>(i) / gridRows * chart.height());
        p.drawLine(chart.left(), y, chart.right(), y);
    }
    // 垂直网格线
    for (int i = 0; i <= gridCols; i++) {
        const int x = chart.left() +
            static_cast<int>(static_cast<float>(i) / gridCols * chart.width());
        p.drawLine(x, chart.top(), x, chart.bottom());
    }
}

// =========================================================
// 辅助绘制：坐标轴标签
// =========================================================
void TempHistoryWidget::drawAxes(QPainter& p, const QRect& chart,
                                  float yMin, float yMax) const {
    const float yRange = yMax - yMin;
    QFont tickFont;
    tickFont.setPointSize(8);
    p.setFont(tickFont);

    // Y 轴（温度）刻度
    const int yTicks = 5;
    for (int i = 0; i <= yTicks; i++) {
        const float frac = static_cast<float>(i) / yTicks;
        const float temp = yMax - frac * yRange;
        const int   y    = chart.top() + static_cast<int>(frac * chart.height());

        p.setPen(QPen(QColor(70, 80, 95), 1));
        p.drawLine(chart.left() - 4, y, chart.left(), y);

        p.setPen(QColor(160, 168, 180));
        p.drawText(0, y - 9, chart.left() - 6, 18,
                   Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1°").arg(temp, 0, 'f', 0));
    }

    // Y 轴标题（旋转）
    p.save();
    p.setPen(QColor(180, 188, 200));
    p.setFont(QFont("Arial", 9));
    p.translate(10, chart.top() + chart.height() / 2);
    p.rotate(-90.0);
    p.drawText(QRect(-40, -10, 80, 20), Qt::AlignCenter, "温度 (°C)");
    p.restore();

    // X 轴（时间）刻度
    const int totalSec = static_cast<int>(m_history.size()) / 10; // 100ms per point
    const int xTicks = 6;
    p.setPen(QColor(160, 168, 180));
    for (int i = 0; i <= xTicks; i++) {
        const float frac = static_cast<float>(i) / xTicks;
        const int   x    = chart.left() + static_cast<int>(frac * chart.width());
        const int   sec  = static_cast<int>((1.0f - frac) * totalSec);

        p.setPen(QPen(QColor(70, 80, 95), 1));
        p.drawLine(x, chart.bottom(), x, chart.bottom() + 4);

        p.setPen(QColor(160, 168, 180));
        const QString lbl = (sec == 0) ? "现在" : QString("-%1s").arg(sec);
        p.drawText(x - 20, chart.bottom() + 6, 40, 16, Qt::AlignCenter, lbl);
    }

    // X 轴标题
    p.setPen(QColor(180, 188, 200));
    p.setFont(QFont("Arial", 9));
    p.drawText(chart.left(), chart.bottom() + 26,
               chart.width(), 16, Qt::AlignCenter, "时间");
}

// =========================================================
// 辅助绘制：折线
// =========================================================
void TempHistoryWidget::drawCurve(QPainter& p, const QRect& chart,
                                   float yMin, float yMax,
                                   const std::deque<float>& data,
                                   const QColor& color) const {
    if (data.size() < 2) return;

    const float yRange  = (yMax - yMin > 0.001f) ? (yMax - yMin) : 1.0f;
    const int   n       = static_cast<int>(data.size());
    const int   offset  = MAX_POINTS - n; // 数据不满 MAX_POINTS 时右对齐

    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    QPointF prev;
    bool hasPrev = false;

    for (int i = 0; i < n; i++) {
        const float fx = static_cast<float>(i + offset) / (MAX_POINTS - 1);
        const int   x  = chart.left() + static_cast<int>(fx * chart.width());
        const int   y  = chart.bottom() -
                         static_cast<int>((data[i] - yMin) / yRange * chart.height());
        const QPointF cur(x, std::max(chart.top(), std::min(chart.bottom(), y)));

        if (hasPrev) {
            p.drawLine(prev, cur);
        }
        prev    = cur;
        hasPrev = true;
    }
}
