# hemoview

[![build](https://github.com/bestxjh/hemoview/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/bestxjh/hemoview/actions/workflows/build.yml)

血涂片（blood smear）显微图像的**查看 + 白细胞候选检测**原型。Qt 6 + OpenCV + C++17，Windows / MinGW 桌面程序。

> ⚠️ 个人学习用的原型项目，**不用于任何临床诊断**。

## 这个项目是干什么的

一句话：把一张显微图像打开、看清楚，并自动圈出可疑的细胞位置，给后续人工判读/分类当输入。

具体能力：

- **看图**：打开 PNG / TIFF / BMP / JPEG，滚轮缩放（0.05×–40×，以鼠标位置为中心）、左键拖拽平移、`Ctrl+0` 适应窗口。
- **检测**：`Ctrl+D` 跑一次形态学检测，绿色方框 = 候选细胞外接框，绿色圆点 = 质心；状态栏显示候选数量和耗时。
- **交互**：图片直接拖进窗口就能打开；换图会自动清掉上一张的检测框。

检测策略目前是照**血涂片**调的：细胞核在浅色背景上偏深，所以走“反相 + Otsu”找深色区域。
这套骨架不绑定标本类型——要换成 H&E 染色的组织切片（肝、肾等）时，主要改
`makeBinaryMask()` 里的预处理和阈值策略（例如换成颜色反卷积），界面、覆盖物、测试框架都不用动。

## 截图

主窗口（打开 `samples/sample_smear.png` 后按 `Ctrl+D`）：

![主窗口](docs/ui_preview.png)

检测框特写（框线是 cosmetic pen，放大后仍是 1px）：

![检测框](docs/overlay_preview.png)

## 检测流程

`detectCellsEx()` 的流水线，全部在 `src/detection/cell_detector.cpp`：

| 步骤        | 做法                                                   | 目的                       |
| ----------- | ------------------------------------------------------ | -------------------------- |
| 1. 灰度化   | `toGray8()`：按显式 `ColorOrder` 转 8 位灰度       | 后续只处理单通道           |
| 2. 去噪     | `GaussianBlur`，核大小 `blurKernel`（偶数自动 +1） | 压掉涂片背景噪点           |
| 3. 二值化   | `THRESH_BINARY_INV \| THRESH_OTSU`                    | 深色细胞核 → 白色前景     |
| 4. 开运算   | `MORPH_OPEN` + 3×3 椭圆核                           | 去掉细碎噪点和毛刺         |
| 5. 找轮廓   | `findContours(RETR_EXTERNAL)`                        | 每个连通域一个候选         |
| 6. 面积过滤 | `minArea ≤ area ≤ maxArea`                         | 丢掉噪点和大片成团区域     |
| 7. 质心     | `moments()` 算 `(m10/m00, m01/m00)`                | 给每个细胞一个中心点       |
| 8. 排序     | 先按 `x` 再按 `y`                                  | 输出顺序稳定，便于肉眼对照 |

可调参数（`DetectionParams`，目前用默认值）：

| 参数           | 默认 | 含义                             |
| -------------- | ---- | -------------------------------- |
| `minArea`    | 50   | 小于这个面积（像素）的当噪点丢掉 |
| `maxArea`    | 5000 | 大于这个面积的当背景/成片丢掉    |
| `blurKernel` | 5    | 高斯核大小                       |

接口契约（有单测守着）：

- 只接受 `CV_8U`；16U/32F 会被 `toGray8()` **明确拒绝**并返回错误，不会静默截断；
- 颜色顺序必须由调用方显式给（`ColorOrder::Gray/BGR/RGB/BGRA/RGBA`），不靠猜；
- 失败通过返回值的 `error` 字段报告，不向调用方抛异常；
- 空图对 `detectCellsEx()` 是合法输入，返回“成功 + 空结果”。

## 目录结构

```
src/main.cpp                  入口：QApplication + MainWindow
src/mainwindow.*              主窗口：菜单、拖拽打开、状态栏、检测动作
src/image_view.*              QGraphicsView 看图控件：缩放/平移/适应窗口 + 检测覆盖物
src/imaging/image_loader.*    读图：Qt 解码 或 OpenCV 解码（HEMOVIEW_WITH_OPENCV 切换）
src/detection/cell_detector.* 灰度转换 + Otsu + 形态学 + 轮廓筛选
tests/                        6 个测试，含离屏渲染的 UI 冒烟
samples/sample_smear.png      合成样本（8 个圆点，用来验证检测链路）
docs/                         README 用的截图
```

## 环境

| 组件             | 本机路径                                        | 说明                                               |
| ---------------- | ----------------------------------------------- | -------------------------------------------------- |
| Qt 6.12 (MinGW)  | `D:\Qt\6.12.0\mingw_64`                       | Core / Gui / Widgets                               |
| MinGW 13.1 (g++) | `D:\Qt\Tools\mingw1310_64`                    | 必须和 Qt 同一套编译器                             |
| CMake / Ninja    | `D:\Qt\Tools\CMake_64`、`D:\Qt\Tools\Ninja` | CMake ≥ 3.21                                      |
| OpenCV 4.10      | `D:\libs\opencv-mingw`                        | **MinGW 静态库**，在 `x64/mingw/staticlib` |

没有 OpenCV 也能编：`build.cmd -NoOpenCV` 会走 Qt 自带解码、不编检测模块。

## 构建

```bat
build.cmd              :: 构建（默认链接 OpenCV）
build.cmd -Test        :: 构建 + 跑 ctest
build.cmd -Clean       :: 清掉 build 目录重新构建
build.cmd -NoOpenCV    :: 只编 Qt 解码版
```

产物在 `build\hemoview.exe`。脚本做的事就是固定那套工具链：

```
cmake -S . -B build -G Ninja
      -DCMAKE_CXX_COMPILER=D:\Qt\Tools\mingw1310_64\bin\g++.exe
      -DCMAKE_PREFIX_PATH=D:\Qt\6.12.0\mingw_64
      -DHEMOVIEW_WITH_OPENCV=ON -DOpenCV_DIR=D:\libs\opencv-mingw -DOpenCV_STATIC=ON
cmake --build build
```

> `build.ps1` 特意写成纯 ASCII：PowerShell 5.1 会把无 BOM 的 UTF-8 当 GBK 读，中文注释会让脚本直接语法报错。

VS Code 里打开本目录也能直接用 CMake Tools（`cmake.configureSettings` 已写在 `.vscode/settings.json`），
IntelliSense 走 `build/compile_commands.json`。

## 运行

```bat
run.cmd                            :: 启动（自动带上 Qt/MinGW 的 DLL 搜索路径）
run.cmd samples\sample_smear.png   :: 启动并直接打开一张图
deploy.cmd                         :: 把 Qt DLL 和插件拷到 build\，之后可直接双击 exe
```

## 界面操作

| 操作                             | 快捷键           |
| -------------------------------- | ---------------- |
| 打开图片（或直接把文件拖进窗口） | `Ctrl+O`       |
| 适应窗口                         | `Ctrl+0`       |
| 滚轮缩放 / 左键拖拽平移          | 鼠标             |
| 检测细胞                         | `Ctrl+D`       |
| 清除检测框                       | `Ctrl+Shift+X` |
| 退出                             | `Ctrl+Q`       |

## 测试

```bat
build.cmd -Test
```

| 测试              | 覆盖什么                                                                    |
| ----------------- | --------------------------------------------------------------------------- |
| `image_loader`  | 写一张 BMP 再读回来；不存在的文件返回错误而不是崩                           |
| `gray`          | 灰度入口的契约：通道/位深/颜色顺序/失败路径                                 |
| `cell_detector` | 合成图：空图、纯背景、单细胞、双细胞、噪点、超大色块、BGR、可重复性         |
| `sample`        | 真样本 `samples/sample_smear.png` 跑完整链路，检查框不越界                |
| `overlay`       | 离屏渲染“图上画框”，产出 `build/overlay_preview.png`                    |
| `ui`            | 端到端：建主窗口 → 打开图 → 触发 `detectCells` 槽 → 检查状态栏和覆盖物 |

## 已知限制

- **只吃 8 位图**：16U/32F（很多显微镜/相机原始输出）会返回错误，需要先做窗宽窗位或降位深。
- **参数不能调**：`minArea` / `maxArea` / `blurKernel` 写死在默认值，界面上没有入口。
- **粘连细胞会漏**：两个细胞贴在一起被当成一个连通域，面积超过 `maxArea` 就被过滤掉，需要距离变换 + 分水岭。
- **检测是同步的**：大图会短暂卡界面（800×600 实测 2–3 ms，问题不大，但 4K 图要挪到线程里）。
- **检测要重读文件**：按 `m_currentPath` 用 `cv::imread` 重新读原图，图片被移动/删除后会弹“读不到图片”。
- **只到“候选框”为止**：没有 WBC 分类、没有比例尺/标定、没有 ROI、没有批量导出。
- **未适配 OpenCV 5**：`cv::contourArea` / `cv::moments` / `cv::boundingRect` 在 5.0 的 `imgproc.hpp` 里不再导出（MSYS2 仓库已升到 5.0，所以那边 CI 只编 Qt 部分）。

## 路线图

- [ ] 参数面板：滑杆调 `minArea`/`maxArea`/`blurKernel`，实时重算
- [ ] 粘连细胞分割：距离变换 + 分水岭
- [ ] 覆盖物开关、点选高亮、点击框显示该细胞裁剪图
- [ ] 结果导出 CSV/JSON（编号、面积、质心、外接框）
- [ ] 批量处理目录 + 汇总表
- [ ] 组织切片支持：H&E 颜色反卷积替代灰度 Otsu（肝、肾等）

## 持续集成

`.github/workflows/build.yml` 在每次 push / PR 时跑两个 job：

| job       | 环境                                              | 做什么                                     |
| --------- | ------------------------------------------------- | ------------------------------------------ |
| `linux`   | Ubuntu 24.04 + apt 的 Qt 6 / OpenCV 4              | 配置、构建、跑全部 6 个测试（离屏平台）     |
| `windows` | windows-latest + MSYS2（MinGW Qt 6.12）            | Qt-only 构建：验证 moc / 窗口 / 看图控件能在 MinGW 下编译 |

本机是 Qt 官方安装包 + MinGW 静态 OpenCV，CI 用发行版的包，两边路径不同，`CMakeLists.txt` 都能自动找到。

## 许可证

[MIT](LICENSE) © 2026 bestxjh

## 免责声明

本项目仅供学习与算法验证，输出结果不构成任何医学结论，**禁止用于临床诊断或治疗决策**。

