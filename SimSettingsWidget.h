#pragma once

// =========================================================
// SimSettingsWidget.h — 仿真参数设置面板
//
// 提供以下可调节参数：
//   - 动画速度（时间步长）
//   - 三个温度波形的幅值
//   - 线框渲染模式开关
//   - 球体精度选择
//   - 重置视角按钮
// =========================================================

#include <QWidget>

class QSlider;
class QLabel;
class QCheckBox;
class QComboBox;
class QPushButton;

class SimSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SimSettingsWidget(QWidget* parent = nullptr);

signals:
    void timeStepChanged(float step);           ///< 0.01 ~ 0.20
    void waveAmp1Changed(float amp);            ///< 0 ~ 50
    void waveAmp2Changed(float amp);            ///< 0 ~ 50
    void waveAmp3Changed(float amp);            ///< 0 ~ 50
    void wireframeToggled(bool on);
    void resetRotationRequested();
    void sphereResolutionChanged(int rings, int sectors);

private slots:
    void onSpeedSliderChanged(int value);
    void onAmp1SliderChanged(int value);
    void onAmp2SliderChanged(int value);
    void onAmp3SliderChanged(int value);
    void onWireframeChanged(Qt::CheckState state);
    void onResolutionChanged(int index);
    void onResetRotationClicked();

private:
    /** 生成带标签和当前值显示的滑块行 */
    QWidget* makeSliderRow(const QString& label,
                           int min, int max, int defaultVal,
                           QSlider*& sliderOut,
                           QLabel*& valueLabelOut);

    // ---- 控件 ----
    QSlider*     m_speedSlider  {nullptr};
    QSlider*     m_amp1Slider   {nullptr};
    QSlider*     m_amp2Slider   {nullptr};
    QSlider*     m_amp3Slider   {nullptr};
    QLabel*      m_speedLabel   {nullptr};
    QLabel*      m_amp1Label    {nullptr};
    QLabel*      m_amp2Label    {nullptr};
    QLabel*      m_amp3Label    {nullptr};
    QCheckBox*   m_wireframeBox {nullptr};
    QComboBox*   m_resCombo     {nullptr};
    QPushButton* m_resetBtn     {nullptr};
};
