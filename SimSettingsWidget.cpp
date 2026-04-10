#include "SimSettingsWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QSlider>
#include <QLabel>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QFrame>
#include <QFont>

// =========================================================
// SimSettingsWidget.cpp — 仿真参数设置面板实现
// =========================================================

SimSettingsWidget::SimSettingsWidget(QWidget* parent)
    : QWidget(parent)
{
    setStyleSheet("background-color: #0d1117; color: #c9d1d9;");

    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(16, 16, 16, 16);
    main->setSpacing(14);

    // =========================================================
    // 1. 动画速度
    // =========================================================
    QGroupBox* speedGroup = new QGroupBox("动画速度", this);
    speedGroup->setStyleSheet(
        "QGroupBox { color: #8b949e; border: 1px solid #30363d; "
        "border-radius: 6px; margin-top: 6px; padding-top: 6px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 8px; }");

    QVBoxLayout* speedLayout = new QVBoxLayout(speedGroup);
    speedLayout->addWidget(makeSliderRow(
        "时间步长:", 1, 20, 5, m_speedSlider, m_speedLabel));

    QLabel* speedHint = new QLabel("（值越大，温度变化越快）", this);
    speedHint->setStyleSheet("color: #6e7681; font-size: 8pt;");
    speedLayout->addWidget(speedHint);
    main->addWidget(speedGroup);

    // =========================================================
    // 2. 温度波形参数
    // =========================================================
    QGroupBox* waveGroup = new QGroupBox("温度波形幅值 (°C)", this);
    waveGroup->setStyleSheet(speedGroup->styleSheet());
    QVBoxLayout* waveLayout = new QVBoxLayout(waveGroup);

    waveLayout->addWidget(makeSliderRow(
        "波形 1:", 0, 50, 25, m_amp1Slider, m_amp1Label));
    waveLayout->addWidget(makeSliderRow(
        "波形 2:", 0, 50, 15, m_amp2Slider, m_amp2Label));
    waveLayout->addWidget(makeSliderRow(
        "波形 3:", 0, 50, 10, m_amp3Slider, m_amp3Label));

    QLabel* waveHint = new QLabel(
        "公式: T = 50 + A₁·sin(t+x) + A₂·cos(t+y) + A₃·sin(t+z)", this);
    waveHint->setStyleSheet("color: #6e7681; font-size: 8pt;");
    waveHint->setWordWrap(true);
    waveLayout->addWidget(waveHint);
    main->addWidget(waveGroup);

    // =========================================================
    // 3. 渲染选项
    // =========================================================
    QGroupBox* renderGroup = new QGroupBox("渲染选项", this);
    renderGroup->setStyleSheet(speedGroup->styleSheet());
    QVBoxLayout* renderLayout = new QVBoxLayout(renderGroup);

    // 线框模式
    m_wireframeBox = new QCheckBox("线框模式（Wireframe）", this);
    m_wireframeBox->setStyleSheet("QCheckBox { color: #c9d1d9; }");
    renderLayout->addWidget(m_wireframeBox);

    // 球体精度
    QHBoxLayout* resRow = new QHBoxLayout();
    QLabel* resLabel = new QLabel("球体精度:", this);
    m_resCombo = new QComboBox(this);
    m_resCombo->addItem("低  (30×30)",  QVariant::fromValue(QPair<int,int>{30, 30}));
    m_resCombo->addItem("中  (60×60)",  QVariant::fromValue(QPair<int,int>{60, 60}));
    m_resCombo->addItem("高  (90×90)",  QVariant::fromValue(QPair<int,int>{90, 90}));
    m_resCombo->addItem("超高(120×120)", QVariant::fromValue(QPair<int,int>{120, 120}));
    m_resCombo->setCurrentIndex(1); // 默认"中"
    m_resCombo->setStyleSheet(
        "QComboBox { background: #161b22; color: #c9d1d9; "
        "border: 1px solid #30363d; border-radius: 4px; padding: 3px 6px; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background: #161b22; color: #c9d1d9; "
        "selection-background-color: #1f6feb; }");
    resRow->addWidget(resLabel);
    resRow->addWidget(m_resCombo, 1);
    renderLayout->addLayout(resRow);

    QLabel* resHint = new QLabel("（切换精度会重建球体网格）", this);
    resHint->setStyleSheet("color: #6e7681; font-size: 8pt;");
    renderLayout->addWidget(resHint);
    main->addWidget(renderGroup);

    // =========================================================
    // 4. 操作按钮
    // =========================================================
    QGroupBox* actionGroup = new QGroupBox("快捷操作", this);
    actionGroup->setStyleSheet(speedGroup->styleSheet());
    QVBoxLayout* actionLayout = new QVBoxLayout(actionGroup);

    m_resetBtn = new QPushButton("重置视角", this);
    m_resetBtn->setMinimumHeight(34);
    m_resetBtn->setStyleSheet(
        "QPushButton { background: #21262d; color: #c9d1d9; "
        "border: 1px solid #30363d; border-radius: 6px; font-size: 11pt; }"
        "QPushButton:hover   { background: #30363d; border-color: #8b949e; }"
        "QPushButton:pressed { background: #161b22; }");
    actionLayout->addWidget(m_resetBtn);
    main->addWidget(actionGroup);

    // =========================================================
    // 5. 关于信息
    // =========================================================
    QGroupBox* aboutGroup = new QGroupBox("关于", this);
    aboutGroup->setStyleSheet(speedGroup->styleSheet());
    QVBoxLayout* aboutLayout = new QVBoxLayout(aboutGroup);

    auto addAboutLine = [&](const QString& text) {
        QLabel* lbl = new QLabel(text, this);
        lbl->setStyleSheet("color: #8b949e; font-size: 8pt;");
        lbl->setWordWrap(true);
        aboutLayout->addWidget(lbl);
    };
    addAboutLine("版本: 1.0.0");
    addAboutLine("技术栈: Qt6 + OpenGL 3.3 Core + GLSL");
    addAboutLine("渲染: Blinn-Phong 光照 + 1D LUT 温度映射");
    addAboutLine("数据: 多频正弦波仿真，可扩展接入真实传感器");
    main->addWidget(aboutGroup);

    main->addStretch();

    // =========================================================
    // 连接信号
    // =========================================================
    connect(m_speedSlider,  &QSlider::valueChanged, this, &SimSettingsWidget::onSpeedSliderChanged);
    connect(m_amp1Slider,   &QSlider::valueChanged, this, &SimSettingsWidget::onAmp1SliderChanged);
    connect(m_amp2Slider,   &QSlider::valueChanged, this, &SimSettingsWidget::onAmp2SliderChanged);
    connect(m_amp3Slider,   &QSlider::valueChanged, this, &SimSettingsWidget::onAmp3SliderChanged);
    connect(m_wireframeBox, &QCheckBox::stateChanged, this, [this](int s){ onWireframeChanged(Qt::CheckState(s)); });
    connect(m_resCombo,     QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SimSettingsWidget::onResolutionChanged);
    connect(m_resetBtn,     &QPushButton::clicked, this, &SimSettingsWidget::onResetRotationClicked);
}

// =========================================================
// 辅助：构建带标签和数值的滑块行
// =========================================================
QWidget* SimSettingsWidget::makeSliderRow(const QString& label,
                                           int minVal, int maxVal, int defaultVal,
                                           QSlider*& sliderOut,
                                           QLabel*& valueLabelOut) {
    QWidget* row = new QWidget(this);
    row->setStyleSheet("background: transparent;");
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 2, 0, 2);
    layout->setSpacing(8);

    QLabel* lbl = new QLabel(label, this);
    lbl->setFixedWidth(60);
    lbl->setStyleSheet("color: #c9d1d9; font-size: 9pt;");

    sliderOut = new QSlider(Qt::Horizontal, this);
    sliderOut->setRange(minVal, maxVal);
    sliderOut->setValue(defaultVal);
    sliderOut->setStyleSheet(
        "QSlider::groove:horizontal { height: 4px; background: #30363d; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 14px; height: 14px; margin: -5px 0; "
        "background: #1f6feb; border-radius: 7px; }"
        "QSlider::sub-page:horizontal { background: #1f6feb; border-radius: 2px; }");

    valueLabelOut = new QLabel(QString::number(defaultVal), this);
    valueLabelOut->setFixedWidth(32);
    valueLabelOut->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    valueLabelOut->setStyleSheet("color: #58a6ff; font-size: 9pt; font-weight: bold;");

    layout->addWidget(lbl);
    layout->addWidget(sliderOut, 1);
    layout->addWidget(valueLabelOut);
    return row;
}

// =========================================================
// 槽函数
// =========================================================

void SimSettingsWidget::onSpeedSliderChanged(int value) {
    m_speedLabel->setText(QString::number(value));
    emit timeStepChanged(value * 0.01f); // 1~20 → 0.01~0.20
}

void SimSettingsWidget::onAmp1SliderChanged(int value) {
    m_amp1Label->setText(QString::number(value));
    emit waveAmp1Changed(static_cast<float>(value));
}

void SimSettingsWidget::onAmp2SliderChanged(int value) {
    m_amp2Label->setText(QString::number(value));
    emit waveAmp2Changed(static_cast<float>(value));
}

void SimSettingsWidget::onAmp3SliderChanged(int value) {
    m_amp3Label->setText(QString::number(value));
    emit waveAmp3Changed(static_cast<float>(value));
}

void SimSettingsWidget::onWireframeChanged(Qt::CheckState state) {
    emit wireframeToggled(state == Qt::Checked);
}

void SimSettingsWidget::onResolutionChanged(int index) {
    const auto pair = m_resCombo->itemData(index).value<QPair<int,int>>();
    emit sphereResolutionChanged(pair.first, pair.second);
}

void SimSettingsWidget::onResetRotationClicked() {
    emit resetRotationRequested();
}
