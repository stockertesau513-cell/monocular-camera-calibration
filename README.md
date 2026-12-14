# 单目相机标定与平面视觉尺寸测量系统

## 1. 项目简介

本项目基于 C++17 和 OpenCV 开发，实现单目相机内参标定、
镜头畸变校正、重投影误差分析及基于单应矩阵的平面尺寸测量。

使用 OpenCV 公开棋盘格数据集进行实验，并通过留出图像验证
评价标定模型在未参与内参求解的图像上的表现。

## 2. 开发环境

- Ubuntu 24.04.4 LTS
- C++17
- GCC 13.3.0
- CMake 3.28.3
- OpenCV 4.6.0
- Python 3.12.3
- NumPy
- Matplotlib 3.6.3
- Git 2.43.0

## 3. 技术路线

棋盘格图像采集数据
→ 批量角点检测
→ 双检测器备用机制
→ 亚像素角点优化
→ 相机内参标定
→ YAML 参数保存
→ 图像畸变校正
→ 单应矩阵求解
→ 平面尺寸测量
→ 误差统计与可视化

## 4. 核心功能

### 4.1 相机内参标定

- 使用 findChessboardCornersSB 检测棋盘格角点。
- 使用传统检测器作为备用检测方案。
- 对传统检测结果进行 cornerSubPix 亚像素优化。
- 调用 calibrateCamera 求解相机内参及畸变系数。
- 使用 FileStorage 将标定参数保存至 YAML 文件。

### 4.2 图像畸变校正

- 自动读取 YAML 标定参数。
- 使用 undistort 进行镜头畸变校正。
- 输出原始图像与校正图像的对比结果。

### 4.3 重投影误差分析

- 使用 projectPoints 计算理论投影坐标。
- 独立计算逐图及总体 RMS 重投影误差。
- 使用 CSV 保存实验数据。
- 使用 Python 和 Matplotlib 绘制误差柱状图。

### 4.4 平面视觉尺寸测量

- 使用四个参考角点求解单应矩阵。
- 使用 perspectiveTransform 实现平面坐标转换。
- 计算待测点之间的欧氏距离。
- 使用剩余50个角点验证平面映射精度。
- 绘制二维测量误差热力图。

## 5. 实验结果

### 5.1 相机标定结果

| 评价指标 | 实验结果 |
|---|---:|
| 标定图像数量 | 13 |
| 单张图像角点数量 | 54 |
| 总角点观测数量 | 702 |
| 初始检测成功率 | 84.62% |
| 优化后检测成功率 | 100% |
| OpenCV RMS误差 | 0.229718 px |
| 独立计算RMS误差 | 0.229717 px |

### 5.2 平面测量与留出验证

| 指标 | 原始实验 | 留出实验 |
|---|---:|---:|
| 标定图片数量 | 13 | 12 |
| 验证角点数量 | 50 | 50 |
| 理论长度（格） | 4.000000 | 4.000000 |
| 测量长度（格） | 4.003770 | 3.993740 |
| 线段相对误差 | 0.094242% | 0.156489% |
| 平均坐标误差（格） | 0.006169 | 0.009576 |
| 坐标RMSE（格） | 0.007558 | 0.010210 |
| 最大坐标误差（格） | 0.020180 | 0.014967 |

留出实验使用12张图像完成内参标定，
并使用未参与本轮内参标定的 left14.jpg 进行测量验证。

## 6. 实验可视化

### 重投影误差分布

![Reprojection Error](results/full_13/reprojection_errors.png)

### 平面测量误差热力图

![Measurement Heatmap](results/full_13/measurement_heatmap.png)

## 7. 项目结构

```text
cam_calib/
├── CMakeLists.txt
├── main.cpp
├── undistort.cpp
├── measure.cpp
├── plot_errors.py
├── plot_measurement.py
├── README.md
└── results/
    ├── full_13/
    └── holdout_left14/
```

## 8. 编译与运行

### 安装依赖

```bash
sudo apt update
sudo apt install build-essential cmake libopencv-dev \
    python3-numpy python3-matplotlib wget
```

### 下载实验数据

在项目根目录执行：

```bash
for i in $(seq -w 1 14); do
    if [ "$i" != "10" ]; then
        wget -nc "https://raw.githubusercontent.com/opencv/opencv/4.x/samples/data/left${i}.jpg"
    fi
done
```

### 编译程序

```bash
cmake -S . -B build-linux
cmake --build build-linux
```

### 执行相机标定

```bash
./build-linux/corners
```

### 执行畸变校正

```bash
./build-linux/undistort
```

### 执行平面尺寸测量

```bash
./build-linux/measure
```

### 绘制实验图表

```bash
python3 plot_errors.py
python3 plot_measurement.py
```

## 9. 项目局限性

- 当前实验使用公开棋盘格数据集，尚未进行工业现场测试。
- 测量单位为棋盘格边长，尚未验证实际毫米尺度精度。
- 单应矩阵仅适用于指定测量平面及对应的相机姿态。
- 留出验证仅针对一张同数据集图像，尚未进行更广泛的泛化测试。
- 当前使用棋盘格角点验证测量流程，尚未实现任意工业零件的自动轮廓测量。

## 10. 后续优化方向

- 增加真实毫米尺度的固定工位测量实验。
- 增加多组留出图像验证。
- 对比四点与多点单应矩阵估计精度。
- 增加异常点检测及鲁棒估计方法。
