#include "ColorBarWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QLinearGradient>
#include <QFontMetrics>

// =========================================================
// ColorBarWidget.cpp — 温度色标控件实现
// =========================================================

ColorBarWidget::ColorBarWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumWidth(85);
    setMaximumWidth(110);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setToolTip("温度颜色图例\n蓝色=低温，红色=高温");
}

QSize ColorBarWidget::sizeHint() const {
    return QSize(95, 400);
}

QSize ColorBarWidget::minimumSizeHint() const {
    return QSize(85, 200);
}

void ColorBarWidget::setTempRange(float minTemp, float maxTemp) {
    if (minTemp >= maxTemp) return;
    m_minTemp = minTemp;
    m_maxTemp = maxTemp;
    update(); // 触发重绘
}

QColor ColorBarWidget::mapColor(float t) const {
    // 夹紧到 [0, 1]
    t = qBound(0.0f, t, 1.0f);

    float r = 0.0f, g = 0.0f, b = 0.0f;

    if (t < 0.25f) {
        // 蓝 → 青：B保持1，G从0升到1
        const float s = t / 0.25f;
        r = 0.0f; g = s;          b = 1.0f;
    } else if (t < 0.5f) {
        // 青 → 绿：G保持1，B从1降到0
        const float s = (t - 0.25f) / 0.25f;
        r = 0.0f; g = 1.0f;       b = 1.0f - s;
    } else if (t < 0.75f) {
        // 绿 → 黄：G保持1，R从0升到1
        const float s = (t - 0.5f) / 0.25f;
        r = s;    g = 1.0f;       b = 0.0f;
    } else {
        // 黄 → 红：R保持1，G从1降到0
        const float s = (t - 0.75f) / 0.25f;
        r = 1.0f; g = 1.0f - s;  b = 0.0f;
    }

    return QColor::fromRgbF(
        static_cast<double>(r),
        static_cast<double>(g),
        static_cast<double>(b)
    );
}

void ColorBarWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // ---- 布局参数 ----
    const int marginTop    = 20;  // 顶部留白
    const int marginBottom = 20;  // 底部留白
    const int marginLeft   = 10;  // 左侧留白
    const int barWidth     = 22;  // 颜色条宽度
    const int tickLen      = 6;   // 刻度线长度
    const int labelOffsetX = 4;   // 标签与刻度线的间距

    const int barTop    = marginTop;
    const int barBottom = height() - marginBottom;
    const int barHeight = barBottom - barTop;

    if (barHeight <= 0) return;

    // ---- 绘制颜色渐变条 ----
    // 布局：顶部=高温(红)，底部=低温(蓝)
    QRect barRect(marginLeft, barTop, barWidth, barHeight);
    QLinearGradient gradient(barRect.topLeft(), barRect.bottomLeft());

    const int steps = 64;
    for (int i = 0; i <= steps; i++) {
        // i=0 → 顶部 → t=1.0 → 红色（高温）
        // i=steps → 底部 → t=0.0 → 蓝色（低温）
        const float t = 1.0f - static_cast<float>(i) / static_cast<float>(steps);
        gradient.setColorAt(static_cast<double>(i) / static_cast<double>(steps),
                            mapColor(t));
    }

    painter.fillRect(barRect, gradient);

    // 颜色条边框
    painter.setPen(QPen(QColor(180, 180, 180), 1));
    painter.drawRect(barRect);

    // ---- 绘制刻度与标签 ----
    painter.setPen(QColor(220, 220, 220));
    QFont labelFont = painter.font();
    labelFont.setPointSize(8);
    painter.setFont(labelFont);
    QFontMetrics fm(labelFont);

    const int numTicks = 5; // 刻度数量（首尾各1个，共 numTicks+1 条）
    for (int i = 0; i <= numTicks; i++) {
        // 从顶部到底部：高温→低温
        const float frac = static_cast<float>(i) / static_cast<float>(numTicks);
        const float tempVal = m_maxTemp - frac * (m_maxTemp - m_minTemp);
        const int   y       = barTop + static_cast<int>(frac * barHeight);

        // 刻度线
        painter.drawLine(marginLeft + barWidth,
                         y,
                         marginLeft + barWidth + tickLen,
                         y);

        // 标签文字
        const QString label = QString("%1°C").arg(
            static_cast<int>(tempVal));
        const QRect textRect(
            marginLeft + barWidth + tickLen + labelOffsetX,
            y - fm.height() / 2,
            width() - (marginLeft + barWidth + tickLen + labelOffsetX) - 2,
            fm.height()
        );
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, label);
    }

    // ---- 标题（旋转90°写在颜色条左侧）----
    painter.save();
    painter.setPen(QColor(200, 200, 200));
    QFont titleFont = painter.font();
    titleFont.setPointSize(7);
    painter.setFont(titleFont);
    painter.translate(marginLeft - 4, barTop + barHeight / 2);
    painter.rotate(-90.0);
    painter.drawText(QRect(-50, -10, 100, 14), Qt::AlignCenter, "温度 (°C)");
    painter.restore();
}
