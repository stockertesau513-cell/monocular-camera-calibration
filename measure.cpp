#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <fstream>
#include <opencv2/imgproc.hpp>

#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>

int main() {

    // 1. 读取畸变校正后的图像
    cv::Mat gray = cv::imread(
        "undistorted.jpg",
        cv::IMREAD_GRAYSCALE
    );

    if (gray.empty()) {
        std::cerr << "Cannot read image\n";
        return 1;
    }

    // 2. 自动检测棋盘格角点
    const cv::Size boardSize(9, 6);

    std::vector<cv::Point2f> corners;

    bool found = cv::findChessboardCornersSB(
        gray,
        boardSize,
        corners,
        cv::CALIB_CB_EXHAUSTIVE |
        cv::CALIB_CB_ACCURACY
    );

    if (!found || corners.size() != 54) {
        std::cerr << "Chessboard not found\n";
        return 2;
    }

    std::cout << "Detected corners: "
              << corners.size() << '\n';

    // 3. 提取四个参考角点
    std::vector<cv::Point2f> imagePoints = {
        corners[0],
        corners[8],
        corners[53],
        corners[45]
    };

    // 4. 建立对应的平面坐标
    // 单位：棋盘格边长
    const float squareSize = 1.0f;

    std::vector<cv::Point2f> worldPoints = {
        {0, 0},
        {8 * squareSize, 0},
        {8 * squareSize, 5 * squareSize},
        {0, 5 * squareSize}
    };

    // 5. 求解单应矩阵
    cv::Mat H = cv::findHomography(
        imagePoints,
        worldPoints,
        0
    );

    if (H.empty()) {
        std::cerr << "Homography failed\n";
        return 3;
    }

    std::cout << "\nHomography matrix H:\n"
              << H << '\n';

    // 6. 选择两个未参与求解的待测角点
    std::vector<cv::Point2f> testPoints = {
        corners[20],
        corners[24]
    };

    // 7. 像素坐标转换为平面坐标
    std::vector<cv::Point2f> resultPoints;

    cv::perspectiveTransform(
        testPoints,
        resultPoints,
        H
    );

    // 8. 计算距离
    double dx = resultPoints[1].x
              - resultPoints[0].x;

    double dy = resultPoints[1].y
              - resultPoints[0].y;

    double distance = std::sqrt(dx * dx + dy * dy);

    double groundTruth = 4 * squareSize;

    double error = std::abs(distance - groundTruth);

    double relativeError = error / groundTruth * 100;

    // 9. 输出测量结果
    std::cout << std::fixed
              << std::setprecision(6);

    std::cout << "\n===== Measurement Result =====\n";

    std::cout << "Point P: "
              << resultPoints[0] << '\n';

    std::cout << "Point Q: "
              << resultPoints[1] << '\n';

    std::cout << "Measured distance: "
              << distance << " squares\n";

    std::cout << "Ground truth: "
              << groundTruth << " squares\n";

    std::cout << "Absolute error: "
              << error << " squares\n";

    std::cout << "Relative error: "
              << relativeError << " %\n";
// 10. 对所有角点进行平面坐标转换
std::vector<cv::Point2f> mappedCorners;

cv::perspectiveTransform(
    corners,
    mappedCorners,
    H
);

// 11. 创建CSV文件
std::ofstream csv("measurement_errors.csv");

if (!csv.is_open()) {
    std::cerr << "Cannot create CSV file\n";
    return 4;
}

csv << "ID,TrueX,TrueY,MeasuredX,MeasuredY,Error\n";

double sumError = 0.0;
double sumSquaredError = 0.0;
double maxError = 0.0;

int maxErrorID = -1;
int count = 0;

// 12. 遍历所有角点
for (int i = 0; i < 54; ++i) {

    // 排除参与单应矩阵求解的4个参考点
    if (i == 0 || i == 8 || i == 45 || i == 53) {
        continue;
    }

    // 根据角点编号计算理论坐标
    double trueX = (i % 9) * squareSize;
    double trueY = (i / 9) * squareSize;

    // 获取测量坐标
    double measuredX = mappedCorners[i].x;
    double measuredY = mappedCorners[i].y;

    // 计算坐标误差
    double errorX = measuredX - trueX;
    double errorY = measuredY - trueY;

    double pointError = std::sqrt(
        errorX * errorX +
        errorY * errorY
    );

    sumError += pointError;
    sumSquaredError += pointError * pointError;

    if (pointError > maxError) {
        maxError = pointError;
        maxErrorID = i;
    }

    count++;

    // 保存数据
    csv << std::fixed << std::setprecision(9)
        << i << ","
        << trueX << ","
        << trueY << ","
        << measuredX << ","
        << measuredY << ","
        << pointError << '\n';
}

csv.close();

// 13. 计算统计指标
double meanError = sumError / count;

double rmse = std::sqrt(
    sumSquaredError / count
);

// 14. 输出综合测量结果
std::cout << "\n===== Measurement Accuracy =====\n";

std::cout << "Test points: "
          << count << '\n';

std::cout << "Mean error: "
          << meanError << " squares\n";

std::cout << "RMSE: "
          << rmse << " squares\n";

std::cout << "Max error: "
          << maxError << " squares\n";

std::cout << "Max error point ID: "
          << maxErrorID << '\n';

std::cout << "Saved: measurement_errors.csv\n";
    return 0;
}
