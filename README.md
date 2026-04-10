# Temperature Visualizer — 3D 温度数据可视化系统

基于 **Qt6 + OpenGL 3.3 Core** 的桌面应用程序，将动态温度数据实时映射到三维球体表面，
通过蓝→青→绿→黄→红的伪彩色渐变实现类热成像的可视化效果。

---

## 功能说明

| 功能 | 描述 |
|------|------|
| 3D 球体渲染 | UV 球体（60环×60扇），每帧约 7000 个三角面 |
| Blinn-Phong 光照 | 环境光 + 漫反射 + 镜面反射，增强立体感 |
| 温度实时更新 | 每 100ms 更新一次，使用多频正弦波模拟热斑扩散 |
| 伪彩色映射 | 1D 颜色 LUT 纹理（256采样），蓝→红对应低温→高温 |
| 颜色映射范围调节 | 右侧滑块分别控制蓝色/红色对应的温度下限和上限 |
| 实时温度显示 | 显示当前帧的最低、最高、平均仿真温度 |
| 鼠标旋转 | 左键拖拽旋转球体 |
| 滚轮缩放 | 滚动滚轮放大/缩小 |
| 开始/暂停 | 冻结动画仍可旋转查看 |
| 色标图例 | 右侧实时显示温度—颜色对应关系和刻度 |

---

## 项目结构

```
TemperatureVisualizer/
├── CMakeLists.txt          # CMake 构建配置
├── main.cpp                # 入口：配置 OpenGL 格式，创建主窗口
├── MainWindow.h/cpp        # 主窗口：UI 布局，控件绑定
├── GLWidget.h/cpp          # OpenGL 渲染控件：球体、LUT、着色器、动画
├── ColorBarWidget.h/cpp    # 温度色标图例控件（QPainter 绘制）
├── Shader.h/cpp            # GLSL 着色器程序封装
├── resources.qrc           # Qt 资源文件（内嵌着色器）
└── shaders/
    ├── vertex.glsl         # 顶点着色器：传递温度，计算 MVP
    └── fragment.glsl       # 片段着色器：LUT 采样 + Blinn-Phong 光照
```

---

## 依赖说明

| 依赖 | 最低版本 | 说明 |
|------|---------|------|
| Qt6 | 6.2+ | Core, Gui, Widgets, OpenGL, OpenGLWidgets |
| CMake | 3.16+ | 构建系统 |
| C++ 编译器 | C++17 | GCC 9+ / Clang 10+ / MSVC 2019+ |
| OpenGL | 3.3 Core | GPU 驱动需支持 OpenGL 3.3 |

### 平台说明
- **Linux**：需安装 `mesa-libGL-devel` 或 NVIDIA/AMD 闭源驱动
- **macOS**：系统自带 OpenGL 4.1（向下兼容 3.3）；Apple Silicon 通过 Rosetta 或 MoltenVK 支持
- **Windows**：需安装最新显卡驱动；建议使用 MSVC 2022 或 MinGW

---

## 编译步骤

### 方法一：命令行（推荐）

```bash
# 1. 进入项目目录
cd TemperatureVisualizer

# 2. 创建构建目录并配置
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release

# 3. 编译（使用所有可用核心加速）
cmake --build . --parallel

# 4. 运行
./TemperatureVisualizer          # Linux / macOS
TemperatureVisualizer.exe        # Windows
```

### 方法二：Qt Creator

1. 打开 Qt Creator
2. 菜单 → 文件 → 打开文件或项目 → 选择 `CMakeLists.txt`
3. 选择 Qt6 Kit → 配置项目
4. 点击"运行"按钮（Ctrl+R）

### 方法三：指定 Qt 路径（Qt 未加入 PATH 时）

```bash
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64
```

---

## 运行方法

程序启动后：

1. **旋转球体**：在 3D 视图中按住鼠标左键并拖拽
2. **缩放**：滚动鼠标滚轮
3. **调节颜色映射范围**：
   - 拖动右侧"最高温度"滑块 → 改变红色对应的温度上限
   - 拖动右侧"最低温度"滑块 → 改变蓝色对应的温度下限
4. **暂停/继续动画**：点击右下角按钮
5. **查看实时温度**：右侧面板显示当前帧最低/最高/平均温度

---

## 截图示意

```
┌──────────────────────────────────────────────────────────┐
│  温度数据 3D 可视化系统 — Qt6 + OpenGL                    │
├────────────────────────────┬─────────────────────────────┤
│                            │ 80°C ─────────────────────  │
│                            │  │  ████ (红色)             │
│   [球体渲染区域]            │  │  ████                    │
│                            │  │  ████ (黄色)             │
│   表面颜色随时间变化：      │  │  ████                    │
│   - 热点区域呈红/黄色       │  │  ████ (绿色)             │
│   - 冷点区域呈蓝/青色       │  │  ████                    │
│   - 色彩随正弦波动态流动    │  │  ████ (青色)             │
│                            │  │  ████                    │
│                            │  │  ████ (蓝色)             │
│                            │ 20°C ─────────────────────  │
│                            ├─────────────────────────────┤
│                            │ 最高温度: ─────●──── 80°C   │
│                            │ 最低温度: ──●──────── 20°C  │
│                            ├─────────────────────────────┤
│                            │ 最低:  12.3°C               │
│                            │ 最高:  87.6°C               │
│                            │ 均值:  49.9°C               │
│                            ├─────────────────────────────┤
│                            │       [  暂停  ]            │
└────────────────────────────┴─────────────────────────────┘
 操作提示：左键拖拽旋转 | 滚轮缩放 | 调整滑块改变颜色映射范围
```

---

## 核心实现说明

### 温度模拟公式

```
T(x, y, z, t) = 50
              + 25 · sin(t       + x · 3.0)
              + 15 · cos(0.7t    + y · 2.0)
              + 10 · sin(1.3t    + z · 2.5)
```

三个频率的正弦波叠加，产生自然流动的热斑效果。典型范围约 10°C ~ 90°C。

### OpenGL 数据管线

```
CPU (每帧)          GPU (每帧)
─────────────────   ──────────────────────────────────
顶点位置+法线 → StaticDraw VBO  ─→  顶点着色器 (location=0,1)
温度数组      → DynamicDraw VBO ─→  顶点着色器 (location=2) → 插值
颜色 LUT      → 1D Texture      ─→  片段着色器 sampler1D
                                ─→  temp归一化 → LUT采样 → 光照
```

### 关键设计决策

- **分离 VBO**：位置/法线（静态）和温度（动态）使用独立 VBO，每帧只更新温度 VBO，减少带宽消耗
- **1D 纹理 LUT**：颜色映射在 GPU 端完成，避免 CPU 端逐顶点颜色计算
- **QOpenGLVertexArrayObject**：使用 Qt 封装，自动管理 VAO 绑定/解绑，代码更安全
- **定时器架构**：温度更新在主线程 QTimer 中完成，无需多线程同步

---

## 后续扩展建议

### 接入真实传感器
```cpp
// 在 GLWidget 中添加数据接口
void GLWidget::setTemperatureData(const std::vector<float>& temps) {
    if (temps.size() == m_temperatures.size()) {
        m_temperatures = temps;
        update();
    }
}
```
然后通过串口（QSerialPort）、网络（QUdpSocket/QTcpSocket）或共享内存接收传感器数据。

### 接入红外相机
- 接收红外相机输出的 2D 温度矩阵
- 将矩阵映射到球体 UV 坐标：`T(u, v) = infrared_frame[row][col]`
- 推荐相机 SDK：FLIR Lepton（SPI）、Optris PI（USB）

### 其他扩展方向
| 方向 | 实现思路 |
|------|----------|
| 加载真实 3D 模型 | 集成 Assimp 库解析 OBJ/FBX/STL |
| 温度历史录制 | 将每帧数据保存到二进制文件，支持回放 |
| 等温线叠加 | 片段着色器中检测温度梯度，绘制等值线 |
| 多物体场景 | 扩展为场景图，每个物体独立温度场 |
| VTK 集成 | 替换 OpenGL 渲染部分，使用 VTK 进行科学可视化 |
| 导出热图 | 使用 `QOpenGLWidget::grabFramebuffer()` 截图保存 |

---

## 许可证

MIT License — 可自由用于学习、研究和商业项目。
