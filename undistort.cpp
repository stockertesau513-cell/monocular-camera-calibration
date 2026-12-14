
#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <iostream>

int main() {

    // 1. 读取原始图像
    cv::Mat src = cv::imread("left01.jpg");

    if (src.empty()) {
        std::cerr << "Cannot read image\n";
        return 1;
    }

   // 2. 读取 YAML 标定参数
cv::FileStorage fs(
    "calibration.yaml",
    cv::FileStorage::READ
);

if (!fs.isOpened()) {
    std::cerr << "Cannot open calibration.yaml\n";
    return 2;
}

// 3. 定义参数变量
cv::Mat cameraMatrix, distCoeffs;
int width = 0, height = 0;

// 从文件读取参数
fs["camera_matrix"] >> cameraMatrix;
fs["distortion_coefficients"] >> distCoeffs;
fs["image_width"] >> width;
fs["image_height"] >> height;

fs.release();

// 检查标定参数
if (cameraMatrix.rows != 3 ||
    cameraMatrix.cols != 3 ||
    distCoeffs.total() != 5) {
    std::cerr << "Invalid calibration parameters\n";
    return 3;
}

// 检查图像分辨率
if (src.size() != cv::Size(width, height)) {
    std::cerr << "Image size mismatch\n";
    return 4;
}

std::cout << "Calibration parameters loaded!\n";
std::cout << "Camera matrix:\n"
          << cameraMatrix << '\n';
    // 4. 执行畸变校正
    cv::Mat dst;

    cv::undistort(
        src,
        dst,
        cameraMatrix,
        distCoeffs
    );

    // 5. 拼接校正前后的图像
    cv::Mat comparison;
    cv::hconcat(src, dst, comparison);

    // 6. 保存实验结果
    if (!cv::imwrite("undistorted.jpg", dst) ||
        !cv::imwrite("comparison.jpg", comparison)) {
        std::cerr << "Cannot save images\n";
        return 3;
    }

    std::cout << "Undistortion completed!\n";
    std::cout << "Saved: undistorted.jpg\n";
    std::cout << "Saved: comparison.jpg\n";

    return 0;
}
