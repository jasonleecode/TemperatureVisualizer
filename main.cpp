#include <QApplication>
#include <QSurfaceFormat>
#include "MainWindow.h"

// =========================================================
// main.cpp — 应用程序入口
//
// 关键步骤：
//   1. 在创建 QApplication 之前配置 OpenGL 版本和模式
//      （在 macOS 上必须使用 Core Profile 才能访问 OpenGL 3.3+）
//   2. 创建并显示主窗口
// =========================================================

int main(int argc, char* argv[]) {
    // ---- 配置 OpenGL 渲染格式（必须在 QApplication 创建之前）----
    QSurfaceFormat format;
    format.setVersion(3, 3);                          // 请求 OpenGL 3.3
    format.setProfile(QSurfaceFormat::CoreProfile);   // 核心模式（禁用旧接口）
    format.setDepthBufferSize(24);                    // 24位深度缓冲
    format.setStencilBufferSize(8);                   // 8位模板缓冲
    format.setSamples(4);                             // 4x MSAA 抗锯齿
    format.setSwapInterval(1);                        // 垂直同步
    QSurfaceFormat::setDefaultFormat(format);         // 应用为全局默认格式

    QApplication app(argc, argv);
    app.setApplicationName("Temperature Visualizer");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("OpenGL Demo");

    // 创建并显示主窗口
    MainWindow window;
    window.resize(1200, 750);
    window.show();

    return app.exec();
}
