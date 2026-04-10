#pragma once

// =========================================================
// MainWindow.h — 多 Tab 主窗口
//
// Tab 0 "3D 热力球"  — 现有 GLWidget + 颜色条 + 控制滑块
// Tab 1 "2D 热图展开" — HeatMap2DWidget（UV 等矩形投影）
// Tab 2 "温度历史曲线" — TempHistoryWidget（滚动折线图）
// Tab 3 "仿真参数"    — SimSettingsWidget（参数调节面板）
// =========================================================

#include <QMainWindow>

class QTabWidget;
class GLWidget;
class ColorBarWidget;
class HeatMap2DWidget;
class TempHistoryWidget;
class SimSettingsWidget;
class ShipViewWidget;
class CarViewWidget;
class QSlider;
class QLabel;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onStartStopClicked();
    void onMinSliderChanged(int value);
    void onMaxSliderChanged(int value);

    /** 接收 GLWidget 的实时温度统计（含 avg） */
    void onTemperatureRangeChanged(float minTemp, float maxTemp, float avgTemp);

private:
    void setupUI();
    void setupConnections();

    /** 构建 Tab0 内容（原主界面） */
    QWidget* createTab3DView();

    /** 构建 Tab1 内容（2D 热图） */
    QWidget* createTab2DHeatMap();

    /** 构建 Tab2 内容（历史曲线） */
    QWidget* createTabHistory();

    /** 构建 Tab3 内容（仿真参数） */
    QWidget* createTabSettings();

    /** 构建 Tab4 内容（船体传感器视图） */
    QWidget* createTabShipView();

    /** 构建 Tab5 内容（车辆表面温度） */
    QWidget* createTabCarView();

    // ---- 主要控件（跨 Tab 共享）----
    QTabWidget*       m_tabWidget      {nullptr};
    GLWidget*         m_glWidget       {nullptr};  ///< 所有数据的唯一来源

    // ---- Tab 0 专属 ----
    ColorBarWidget*   m_colorBar       {nullptr};
    QSlider*          m_minSlider      {nullptr};
    QSlider*          m_maxSlider      {nullptr};
    QLabel*           m_minValueLabel  {nullptr};
    QLabel*           m_maxValueLabel  {nullptr};
    QLabel*           m_currentTempLabel{nullptr};
    QPushButton*      m_startStopBtn   {nullptr};

    // ---- Tab 1 专属 ----
    HeatMap2DWidget*  m_heatMap2D      {nullptr};
    ColorBarWidget*   m_colorBar2D     {nullptr}; ///< Tab1 专用色标（与 Tab0 同步）

    // ---- Tab 2 专属 ----
    TempHistoryWidget* m_tempHistory   {nullptr};

    // ---- Tab 3 专属 ----
    SimSettingsWidget* m_simSettings   {nullptr};

    // ---- Tab 4 专属 ----
    ShipViewWidget*    m_shipView      {nullptr};

    // ---- Tab 5 专属 ----
    CarViewWidget*     m_carView       {nullptr};
};
