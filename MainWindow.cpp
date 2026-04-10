#include "MainWindow.h"
#include "GLWidget.h"
#include "ColorBarWidget.h"
#include "HeatMap2DWidget.h"
#include "TempHistoryWidget.h"
#include "SimSettingsWidget.h"
#include "ShipViewWidget.h"
#include "CarViewWidget.h"

#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QStatusBar>
#include <QFont>
#include <QSizePolicy>

// =========================================================
// MainWindow.cpp — 多 Tab 主窗口实现
// =========================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("温度数据 3D 可视化系统  —  Qt6 + OpenGL");
    setMinimumSize(960, 640);
    setupUI();
    setupConnections();
}

// =========================================================
// 整体 UI 搭建
// =========================================================

void MainWindow::setupUI() {
    // ---- QTabWidget 作为中心控件 ----
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setDocumentMode(false);
    m_tabWidget->setTabPosition(QTabWidget::North);
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #30363d; background: #0d1117; }"
        "QTabBar::tab { background: #161b22; color: #8b949e; "
        "               padding: 8px 18px; border: 1px solid #30363d; "
        "               border-bottom: none; border-radius: 4px 4px 0 0; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #0d1117; color: #e6edf3; "
        "                        border-bottom-color: #0d1117; }"
        "QTabBar::tab:hover:!selected { background: #21262d; color: #c9d1d9; }"
    );
    setCentralWidget(m_tabWidget);

    // ---- 构建各 Tab ----
    m_tabWidget->addTab(createTabCarView(),   "  车辆表面温度  ");
    m_tabWidget->addTab(createTabShipView(),  "  船体传感器  ");
    m_tabWidget->addTab(createTab3DView(),    "  3D 热力球  ");
    m_tabWidget->addTab(createTab2DHeatMap(), "  2D 热图展开  ");
    m_tabWidget->addTab(createTabHistory(),   "  温度历史曲线  ");
    m_tabWidget->addTab(createTabSettings(),  "  仿真参数  ");

    statusBar()->showMessage(
        "Tab1: 左键拖拽旋转 | 滚轮缩放    "
        "Tab2: 球面 UV 展开热图    "
        "Tab3: 温度历史折线图    "
        "Tab4: 调节仿真参数"
    );
}

// =========================================================
// Tab 0 — 3D 热力球（保留原有完整功能）
// =========================================================

QWidget* MainWindow::createTab3DView() {
    QWidget* page = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    // ---- 左侧：OpenGL 渲染区域 ----
    m_glWidget = new GLWidget(this);
    m_glWidget->setMinimumSize(550, 450);
    m_glWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(m_glWidget, 1);

    // ---- 右侧：控制面板 ----
    QWidget* panel = new QWidget(this);
    panel->setFixedWidth(195);
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(4, 4, 4, 4);
    panelLayout->setSpacing(10);

    // 色标
    m_colorBar = new ColorBarWidget(this);
    panelLayout->addWidget(m_colorBar, 1);

    // 温度映射范围
    QGroupBox* rangeGroup = new QGroupBox("颜色映射范围", this);
    rangeGroup->setStyleSheet(
        "QGroupBox { color: #8b949e; border: 1px solid #30363d; border-radius: 6px; "
        "margin-top: 6px; padding-top: 6px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 8px; }");
    QVBoxLayout* rangeLayout = new QVBoxLayout(rangeGroup);
    rangeLayout->setSpacing(4);

    // 最高温度
    {
        QHBoxLayout* row = new QHBoxLayout();
        row->addWidget(new QLabel("最高温度:", this));
        m_maxValueLabel = new QLabel("80°C", this);
        m_maxValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(m_maxValueLabel);
        rangeLayout->addLayout(row);
        m_maxSlider = new QSlider(Qt::Horizontal, this);
        m_maxSlider->setRange(-50, 200);
        m_maxSlider->setValue(80);
        rangeLayout->addWidget(m_maxSlider);
    }
    {
        QFrame* line = new QFrame(this);
        line->setFrameShape(QFrame::HLine);
        line->setFrameShadow(QFrame::Sunken);
        rangeLayout->addWidget(line);
    }
    // 最低温度
    {
        QHBoxLayout* row = new QHBoxLayout();
        row->addWidget(new QLabel("最低温度:", this));
        m_minValueLabel = new QLabel("20°C", this);
        m_minValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(m_minValueLabel);
        rangeLayout->addLayout(row);
        m_minSlider = new QSlider(Qt::Horizontal, this);
        m_minSlider->setRange(-50, 200);
        m_minSlider->setValue(20);
        rangeLayout->addWidget(m_minSlider);
    }
    panelLayout->addWidget(rangeGroup);

    // 实时温度显示
    QGroupBox* tempGroup = new QGroupBox("实时仿真温度", this);
    tempGroup->setStyleSheet(rangeGroup->styleSheet());
    QVBoxLayout* tempLayout = new QVBoxLayout(tempGroup);
    m_currentTempLabel = new QLabel("等待数据...", this);
    m_currentTempLabel->setAlignment(Qt::AlignCenter);
    m_currentTempLabel->setMinimumHeight(60);
    QFont mono("Courier New", 9, QFont::Bold);
    m_currentTempLabel->setFont(mono);
    m_currentTempLabel->setStyleSheet(
        "QLabel { color:#00FF99; background:#0d1117; "
        "border:1px solid #30363d; border-radius:5px; padding:8px 4px; }");
    tempLayout->addWidget(m_currentTempLabel);
    panelLayout->addWidget(tempGroup);

    // 开始/暂停按钮
    m_startStopBtn = new QPushButton("  暂停", this);
    m_startStopBtn->setMinimumHeight(38);
    m_startStopBtn->setStyleSheet(
        "QPushButton { background:#238636; color:#fff; border:1px solid #2ea043; "
        "border-radius:6px; font-size:13px; font-weight:bold; }"
        "QPushButton:hover   { background:#2ea043; }"
        "QPushButton:pressed { background:#196127; }");
    panelLayout->addWidget(m_startStopBtn);
    panelLayout->addStretch(0);

    layout->addWidget(panel);

    // 初始化色标
    m_colorBar->setTempRange(20.0f, 80.0f);
    return page;
}

// =========================================================
// Tab 1 — 2D 热图展开
// =========================================================

QWidget* MainWindow::createTab2DHeatMap() {
    QWidget* page = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    // 主体：2D 热图
    m_heatMap2D = new HeatMap2DWidget(this);
    layout->addWidget(m_heatMap2D, 1);

    // 右侧：色标 + 说明
    QWidget* panel = new QWidget(this);
    panel->setFixedWidth(130);
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(4, 4, 4, 4);
    panelLayout->setSpacing(8);

    m_colorBar2D = new ColorBarWidget(this);
    panelLayout->addWidget(m_colorBar2D, 1);

    QLabel* hint = new QLabel(
        "球面温度\nUV 展开图\n\n"
        "X轴: 经度\n(0°~360°)\n\n"
        "Y轴: 纬度\n(北极→南极)\n\n"
        "颜色与\n3D视图\n同步映射", this);
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #8b949e; font-size: 8pt;");
    panelLayout->addWidget(hint);

    m_colorBar2D->setTempRange(20.0f, 80.0f);
    layout->addWidget(panel);
    return page;
}

// =========================================================
// Tab 2 — 温度历史曲线
// =========================================================

QWidget* MainWindow::createTabHistory() {
    QWidget* page = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tempHistory = new TempHistoryWidget(this);
    layout->addWidget(m_tempHistory);
    return page;
}

// =========================================================
// Tab 3 — 仿真参数
// =========================================================

QWidget* MainWindow::createTabSettings() {
    m_simSettings = new SimSettingsWidget(this);
    return m_simSettings;
}

// =========================================================
// Tab 4 — 船体传感器温度可视化
// =========================================================

QWidget* MainWindow::createTabShipView() {
    QWidget* page = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    // 主体：3D 船体视图
    m_shipView = new ShipViewWidget(this);
    layout->addWidget(m_shipView, 1);

    // 右侧：说明面板
    QWidget* panel = new QWidget(this);
    panel->setFixedWidth(180);
    panel->setStyleSheet("background-color: #0d1117;");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(10);

    auto addInfo = [&](const QString& text, const QString& color = "#8b949e") {
        QLabel* lbl = new QLabel(text, panel);
        lbl->setWordWrap(true);
        lbl->setStyleSheet(QString("color: %1; font-size: 8pt;").arg(color));
        panelLayout->addWidget(lbl);
    };

    addInfo("船体传感器布局", "#c9d1d9");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("● 左舷 10 个传感器\n  （偏高温，模拟发动机侧）", "#FF8080");
    addInfo("● 右舷 10 个传感器\n  （偏低温）", "#80C0FF");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("颜色映射：");
    addInfo("■ 蓝色 → 低温", "#5096FF");
    addInfo("■ 绿色 → 中温", "#50FF96");
    addInfo("■ 红色 → 高温", "#FF6060");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("插值方法：IDW\n（反距离加权）");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("操作：\n左键拖拽旋转\n滚轮缩放");

    panelLayout->addStretch();
    layout->addWidget(panel);

    return page;
}

// =========================================================
// Tab 5 — 车辆表面温度（OBJ 模型 + IDW 热图）
// =========================================================

QWidget* MainWindow::createTabCarView() {
    QWidget* page = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    // 主体：3D 车辆视图
    m_carView = new CarViewWidget(this);
    layout->addWidget(m_carView, 1);

    // 右侧：说明面板
    QWidget* panel = new QWidget(this);
    panel->setFixedWidth(180);
    panel->setStyleSheet("background-color: #0d1117;");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(10);

    auto addInfo = [&](const QString& text, const QString& color = "#8b949e") {
        QLabel* lbl = new QLabel(text, panel);
        lbl->setWordWrap(true);
        lbl->setStyleSheet(QString("color: %1; font-size: 8pt;").arg(color));
        panelLayout->addWidget(lbl);
    };

    addInfo("车辆表面温度", "#c9d1d9");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("热源布局（IDW 插值）：");
    addInfo("● 前电机\n  （车头，最高温）", "#FF6060");
    addInfo("● 后电机", "#FF8040");
    addInfo("● 四轮制动器", "#FFA040");
    addInfo("● 电池组（底盘）", "#FFD060");
    addInfo("● 座舱电子设备", "#C0E060");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("颜色映射：");
    addInfo("■ 蓝色 → 低温", "#5096FF");
    addInfo("■ 绿色 → 中温", "#50FF96");
    addInfo("■ 红色 → 高温", "#FF6060");
    addInfo("━━━━━━━━━━━━━━━");
    addInfo("操作：\n左键拖拽旋转\n滚轮缩放");

    panelLayout->addStretch();
    layout->addWidget(panel);

    return page;
}

// =========================================================
// 信号连接
// =========================================================

void MainWindow::setupConnections() {
    // ---- Tab0 控件 ----
    connect(m_startStopBtn, &QPushButton::clicked,
            this, &MainWindow::onStartStopClicked);
    connect(m_minSlider, &QSlider::valueChanged,
            this, &MainWindow::onMinSliderChanged);
    connect(m_maxSlider, &QSlider::valueChanged,
            this, &MainWindow::onMaxSliderChanged);

    // ---- GLWidget 数据信号 → 各消费者 ----

    // 温度统计 → MainWindow（更新标签）
    connect(m_glWidget, &GLWidget::temperatureRangeChanged,
            this, &MainWindow::onTemperatureRangeChanged);

    // 温度统计 → TempHistoryWidget（记录历史）
    connect(m_glWidget, &GLWidget::temperatureRangeChanged,
            m_tempHistory, &TempHistoryWidget::addDataPoint);

    // 完整温度数组 → HeatMap2DWidget
    connect(m_glWidget, &GLWidget::temperatureDataUpdated,
            m_heatMap2D, &HeatMap2DWidget::updateTemperatureData);

    // ---- SimSettingsWidget 参数信号 → GLWidget 槽 ----
    connect(m_simSettings, &SimSettingsWidget::timeStepChanged,
            m_glWidget, &GLWidget::setTimeStep);
    connect(m_simSettings, &SimSettingsWidget::waveAmp1Changed,
            m_glWidget, &GLWidget::setWaveAmp1);
    connect(m_simSettings, &SimSettingsWidget::waveAmp2Changed,
            m_glWidget, &GLWidget::setWaveAmp2);
    connect(m_simSettings, &SimSettingsWidget::waveAmp3Changed,
            m_glWidget, &GLWidget::setWaveAmp3);
    connect(m_simSettings, &SimSettingsWidget::wireframeToggled,
            m_glWidget, &GLWidget::setWireframe);
    connect(m_simSettings, &SimSettingsWidget::resetRotationRequested,
            m_glWidget, &GLWidget::resetRotation);
    connect(m_simSettings, &SimSettingsWidget::sphereResolutionChanged,
            m_glWidget, &GLWidget::setSphereResolution);

    // Tab 切换时，确保 2D 热图颜色范围与 Tab0 一致
    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int idx) {
        if (idx == 3) { // Tab3: 2D 热图
            m_heatMap2D->setTempRange(
                static_cast<float>(m_minSlider->value()),
                static_cast<float>(m_maxSlider->value()));
            m_colorBar2D->setTempRange(
                static_cast<float>(m_minSlider->value()),
                static_cast<float>(m_maxSlider->value()));
        }
    });

    // Tab5 车辆温度统计 → 状态栏
    connect(m_carView, &CarViewWidget::statsChanged,
            this, [this](float minT, float maxT, float avgT) {
        if (m_tabWidget->currentIndex() == 0) {
            statusBar()->showMessage(
                QString("车辆表面  最低: %1°C  最高: %2°C  均值: %3°C")
                    .arg(minT, 5, 'f', 1)
                    .arg(maxT, 5, 'f', 1)
                    .arg(avgT, 5, 'f', 1),
                0);
        }
    });

    // Tab4 传感器统计 → 状态栏
    connect(m_shipView, &ShipViewWidget::sensorStatsChanged,
            this, [this](float minT, float maxT, float avgT) {
        statusBar()->showMessage(
            QString("船体传感器  最低: %1°C  最高: %2°C  均值: %3°C")
                .arg(minT, 5, 'f', 1)
                .arg(maxT, 5, 'f', 1)
                .arg(avgT, 5, 'f', 1),
            0 /* 持续显示 */
        );
    });
}

// =========================================================
// 槽函数
// =========================================================

void MainWindow::onStartStopClicked() {
    m_glWidget->toggleAnimation();
    const bool running = m_glWidget->isRunning();
    m_startStopBtn->setText(running ? "  暂停" : "  继续");
    m_startStopBtn->setStyleSheet(running
        ? "QPushButton { background:#238636; color:#fff; border:1px solid #2ea043; "
          "border-radius:6px; font-size:13px; font-weight:bold; }"
          "QPushButton:hover { background:#2ea043; }"
          "QPushButton:pressed { background:#196127; }"
        : "QPushButton { background:#1f6feb; color:#fff; border:1px solid #388bfd; "
          "border-radius:6px; font-size:13px; font-weight:bold; }"
          "QPushButton:hover { background:#388bfd; }"
          "QPushButton:pressed { background:#0d419d; }"
    );
}

void MainWindow::onMinSliderChanged(int value) {
    if (value >= m_maxSlider->value()) {
        m_minSlider->blockSignals(true);
        m_minSlider->setValue(m_maxSlider->value() - 1);
        m_minSlider->blockSignals(false);
        value = m_maxSlider->value() - 1;
    }
    m_minValueLabel->setText(QString("%1°C").arg(value));
    const float fv = static_cast<float>(value);
    const float fmax = static_cast<float>(m_maxSlider->value());
    m_glWidget->setTempDisplayMin(fv);
    m_colorBar->setTempRange(fv, fmax);
    m_heatMap2D->setTempRange(fv, fmax);
    m_colorBar2D->setTempRange(fv, fmax);
}

void MainWindow::onMaxSliderChanged(int value) {
    if (value <= m_minSlider->value()) {
        m_maxSlider->blockSignals(true);
        m_maxSlider->setValue(m_minSlider->value() + 1);
        m_maxSlider->blockSignals(false);
        value = m_minSlider->value() + 1;
    }
    m_maxValueLabel->setText(QString("%1°C").arg(value));
    const float fv = static_cast<float>(value);
    const float fmin = static_cast<float>(m_minSlider->value());
    m_glWidget->setTempDisplayMax(fv);
    m_colorBar->setTempRange(fmin, fv);
    m_heatMap2D->setTempRange(fmin, fv);
    m_colorBar2D->setTempRange(fmin, fv);
}

void MainWindow::onTemperatureRangeChanged(float minTemp, float maxTemp, float avgTemp) {
    m_currentTempLabel->setText(
        QString("最低: %1°C\n最高: %2°C\n均值: %3°C")
            .arg(minTemp, 5, 'f', 1)
            .arg(maxTemp, 5, 'f', 1)
            .arg(avgTemp, 5, 'f', 1)
    );
}
