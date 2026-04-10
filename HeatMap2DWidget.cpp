#include "HeatMap2DWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>

// =========================================================
// HeatMap2DWidget.cpp — 2D UV 展开热图实现
// =========================================================

HeatMap2DWidget::HeatMap2DWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(300, 200);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet("background-color: #0d1117;");
}

QSize HeatMap2DWidget::sizeHint() const {
    return QSize(700, 400);
}

void HeatMap2DWidget::updateTemperatureData(const QVector<float>& temps,
                                             int rings, int sectors) {
    m_temps    = temps;
    m_rings    = rings;
    m_sectors  = sectors;
    m_dataDirty = true;
    update();
}

void HeatMap2DWidget::setTempRange(float minTemp, float maxTemp) {
    if (std::abs(minTemp - m_tempMin) < 0.01f &&
        std::abs(maxTemp - m_tempMax) < 0.01f) return;
    m_tempMin   = minTemp;
    m_tempMax   = maxTemp;
    m_dataDirty = true;
    update();
}

void HeatMap2DWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    m_dataDirty = true; // 尺寸改变后需要重新生成缩放图像
}

// =========================================================
// 颜色映射：蓝 → 青 → 绿 → 黄 → 红
// =========================================================
QRgb HeatMap2DWidget::mapColor(float t) {
    t = std::max(0.0f, std::min(1.0f, t));
    float r, g, b;
    if (t < 0.25f) {
        float s = t / 0.25f;
        r = 0.0f; g = s;    b = 1.0f;
    } else if (t < 0.5f) {
        float s = (t - 0.25f) / 0.25f;
        r = 0.0f; g = 1.0f; b = 1.0f - s;
    } else if (t < 0.75f) {
        float s = (t - 0.5f) / 0.25f;
        r = s;    g = 1.0f; b = 0.0f;
    } else {
        float s = (t - 0.75f) / 0.25f;
        r = 1.0f; g = 1.0f - s; b = 0.0f;
    }
    return qRgb(static_cast<int>(r * 255),
                static_cast<int>(g * 255),
                static_cast<int>(b * 255));
}

// =========================================================
// 重建缓存图像（原始分辨率 = sectors × rings）
// =========================================================
void HeatMap2DWidget::rebuildImage() {
    if (m_rings <= 0 || m_sectors <= 0 || m_temps.isEmpty()) {
        m_cachedImage = QImage();
        return;
    }

    const float range = (m_tempMax - m_tempMin > 0.001f)
                        ? (m_tempMax - m_tempMin) : 1.0f;

    // 原始分辨率图像（每顶点对应一个像素）
    QImage raw(m_sectors, m_rings, QImage::Format_RGB32);
    for (int r = 0; r < m_rings; r++) {
        QRgb* line = reinterpret_cast<QRgb*>(raw.scanLine(r));
        for (int s = 0; s < m_sectors; s++) {
            const int idx = r * m_sectors + s;
            const float temp = (idx < m_temps.size()) ? m_temps[idx] : 50.0f;
            const float t = std::max(0.0f,
                            std::min(1.0f, (temp - m_tempMin) / range));
            line[s] = mapColor(t);
        }
    }

    // 缓存为控件尺寸（平滑缩放）
    m_cachedImage = raw.scaled(size(),
                               Qt::IgnoreAspectRatio,
                               Qt::SmoothTransformation);
    m_dataDirty = false;
}

// =========================================================
// 绘制事件
// =========================================================
void HeatMap2DWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(13, 17, 23));

    // ---- 无数据提示 ----
    if (m_temps.isEmpty()) {
        p.setPen(QColor(100, 110, 125));
        p.setFont(QFont("Arial", 14));
        p.drawText(rect(), Qt::AlignCenter, "等待温度数据...\n（动画运行时自动更新）");
        return;
    }

    // ---- 图像区域布局 ----
    const int marginL = 55;  // 左侧：Y 轴标签
    const int marginR = 20;
    const int marginT = 40;  // 顶部：标题
    const int marginB = 45;  // 底部：X 轴标签

    QRect imgRect(marginL, marginT,
                  width()  - marginL - marginR,
                  height() - marginT - marginB);

    if (imgRect.width() <= 0 || imgRect.height() <= 0) return;

    // ---- 重建图像缓存（数据脏或首次绘制）----
    if (m_dataDirty || m_cachedImage.size() != size()) {
        rebuildImage();
    }

    if (!m_cachedImage.isNull()) {
        // 裁剪到图像区域（原始图像已按 widget 尺寸生成，需按 imgRect 裁剪）
        QImage raw(m_sectors, m_rings, QImage::Format_RGB32);
        const float range = (m_tempMax - m_tempMin > 0.001f)
                            ? (m_tempMax - m_tempMin) : 1.0f;
        for (int r = 0; r < m_rings; r++) {
            QRgb* line = reinterpret_cast<QRgb*>(raw.scanLine(r));
            for (int s = 0; s < m_sectors; s++) {
                const int idx = r * m_sectors + s;
                const float temp = (idx < m_temps.size()) ? m_temps[idx] : 50.0f;
                const float t = std::max(0.0f,
                                std::min(1.0f, (temp - m_tempMin) / range));
                line[s] = mapColor(t);
            }
        }
        p.drawImage(imgRect, raw);
    }

    // ---- 边框 ----
    p.setPen(QPen(QColor(80, 90, 105), 1));
    p.drawRect(imgRect);

    // ---- X 轴刻度（经度）----
    p.setPen(QColor(180, 185, 195));
    QFont tickFont;
    tickFont.setPointSize(8);
    p.setFont(tickFont);

    const int xTicks = 6;
    for (int i = 0; i <= xTicks; i++) {
        const float frac = static_cast<float>(i) / xTicks;
        const int   xi   = imgRect.left() + static_cast<int>(frac * imgRect.width());
        const int   deg  = static_cast<int>(frac * 360.0f);

        p.drawLine(xi, imgRect.bottom(), xi, imgRect.bottom() + 4);
        const QString lbl = QString("%1°").arg(deg);
        p.drawText(xi - 15, imgRect.bottom() + 6, 30, 16,
                   Qt::AlignCenter, lbl);
    }
    // X 轴标题
    p.setPen(QColor(200, 205, 215));
    p.setFont(QFont("Arial", 9));
    p.drawText(imgRect.left(), imgRect.bottom() + 24,
               imgRect.width(), 18, Qt::AlignCenter, "经度 (°)");

    // ---- Y 轴刻度（纬度）----
    p.setPen(QColor(180, 185, 195));
    p.setFont(tickFont);

    const int yTicks = 4;
    for (int i = 0; i <= yTicks; i++) {
        const float frac = static_cast<float>(i) / yTicks;
        const int   yi   = imgRect.top() + static_cast<int>(frac * imgRect.height());
        const int   deg  = static_cast<int>(frac * 180.0f);

        p.drawLine(imgRect.left() - 4, yi, imgRect.left(), yi);
        const QString lbl = QString("%1°").arg(deg);
        p.drawText(0, yi - 8, marginL - 6, 16, Qt::AlignRight | Qt::AlignVCenter, lbl);
    }
    // Y 轴标题（旋转）
    p.save();
    p.setPen(QColor(200, 205, 215));
    p.setFont(QFont("Arial", 9));
    p.translate(12, imgRect.top() + imgRect.height() / 2);
    p.rotate(-90.0);
    p.drawText(QRect(-40, -10, 80, 20), Qt::AlignCenter, "纬度 (°)");
    p.restore();

    // ---- 标题 ----
    p.setPen(QColor(220, 225, 235));
    p.setFont(QFont("Arial", 11, QFont::Bold));
    p.drawText(imgRect.left(), 5, imgRect.width(), marginT - 5,
               Qt::AlignCenter, "球面温度展开图（UV 等矩形投影）");

    // ---- 右上角温度范围信息 ----
    p.setPen(QColor(160, 165, 175));
    p.setFont(QFont("Courier New", 8));
    const QString rangeInfo = QString("映射范围: %1°C ~ %2°C")
                                  .arg(m_tempMin, 0, 'f', 0)
                                  .arg(m_tempMax, 0, 'f', 0);
    p.drawText(imgRect.right() - 180, 10, 180, 20,
               Qt::AlignRight | Qt::AlignVCenter, rangeInfo);
}
