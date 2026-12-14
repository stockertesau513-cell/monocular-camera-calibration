#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
#include <filesystem>

int main() {
    // 1. 搜索所有图片
    std::vector<cv::String> imageFiles;
    cv::glob("left*.jpg", imageFiles, false);

    if (imageFiles.empty()) {
        std::cerr << "No images found!\n";
        return 1;
    }

    // 2. 棋盘格参数：9x6 内部角点
    const cv::Size boardSize(9, 6);
    const float squareSize = 1.0f;  
    // 说明：这里先用 1.0 作为单位边长（单位可理解为“格”）
    // 因为当前官方样图没有真实毫米尺寸。
    // 这不会影响本阶段内参标定流程，后面做毫米测量时再换成真实尺寸。

    // 3. 构造单张棋盘格的世界坐标
    std::vector<cv::Point3f> objTemplate;
    for (int i = 0; i < boardSize.height; ++i) {
        for (int j = 0; j < boardSize.width; ++j) {
            objTemplate.emplace_back(j * squareSize, i * squareSize, 0.0f);
        }
    }

    // 4. 存储所有有效图像的 3D-2D 对应
    std::vector<std::vector<cv::Point3f>> objectPoints;
    std::vector<std::vector<cv::Point2f>> imagePoints;
    std::vector<std::string> validImageNames;
    cv::Size imageSize;
    int validCount = 0;

    for (const auto& imagePath : imageFiles) {
        cv::Mat img = cv::imread(imagePath);
        if (img.empty()) {
            std::cout << imagePath << " : READ FAILED\n";
            continue;
        }

        if (imageSize.empty()) {
            imageSize = img.size();
        }

        cv::Mat gray;
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);

        std::vector<cv::Point2f> corners;

        // 主检测器：SB
        bool found = cv::findChessboardCornersSB(
            gray,
            boardSize,
            corners,
            cv::CALIB_CB_EXHAUSTIVE |
            cv::CALIB_CB_ACCURACY
        );

        // 备用检测器：传统方法 + 亚像素优化
        if (!found) {
            corners.clear();

            found = cv::findChessboardCorners(
                gray,
                boardSize,
                corners,
                cv::CALIB_CB_ADAPTIVE_THRESH |
                cv::CALIB_CB_NORMALIZE_IMAGE
            );

            if (found) {
                cv::cornerSubPix(
                    gray,
                    corners,
                    cv::Size(11, 11),
                    cv::Size(-1, -1),
                    cv::TermCriteria(
                        cv::TermCriteria::EPS | cv::TermCriteria::COUNT,
                        30,
                        0.01
                    )
                );
            }
        }

        std::filesystem::path path(imagePath);
        std::string filename = path.filename().string();

        if (found && corners.size() == 54) {
            imagePoints.push_back(corners);
            objectPoints.push_back(objTemplate);
            validImageNames.push_back(filename);
            validCount++;
            std::cout << filename << " : USED (" 
                      << corners.size() << " corners)\n";
        } else {
            std::cout << filename << " : SKIPPED\n";
        }
    }

    if (imagePoints.size() < 3) {
        std::cerr << "Not enough valid images for calibration!\n";
        return 2;
    }

    // 5. 相机标定
    cv::Mat cameraMatrix, distCoeffs;
    std::vector<cv::Mat> rvecs, tvecs;

    double rms = cv::calibrateCamera(
        objectPoints,
        imagePoints,
        imageSize,
        cameraMatrix,
        distCoeffs,
        rvecs,
        tvecs
    );

    // 6. 输出结果
    std::cout << "\n========== Calibration Result ==========\n";
    std::cout << "Valid images: " << validCount << '\n';
    std::cout << "Image size: " << imageSize.width << " x " << imageSize.height << '\n';
    std::cout << "RMS reprojection error: " << rms << '\n';

    std::cout << "\nCamera matrix K =\n" << cameraMatrix << '\n';
    std::cout << "\nDistortion coefficients D =\n" << distCoeffs << '\n';
// 7. 保存相机标定参数
cv::FileStorage fs(
    "calibration.yaml",
    cv::FileStorage::WRITE
);

if (!fs.isOpened()) {
    std::cerr << "Cannot create calibration.yaml\n";
    return 3;
}

fs << "image_width" << imageSize.width;
fs << "image_height" << imageSize.height;
fs << "camera_matrix" << cameraMatrix;
fs << "distortion_coefficients" << distCoeffs;
fs << "rms_error" << rms;
fs << "valid_images" << validCount;

fs.release();

std::cout << "\nSaved: calibration.yaml\n";

// 8. 逐图重投影误差分析
std::ofstream csv("reprojection_errors.csv");

if (!csv.is_open()) {
    std::cerr << "Cannot create CSV file\n";
    return 4;
}

csv << "Image,Corners,RMS_px\n";

double totalSquaredError = 0.0;
size_t totalPoints = 0;

std::cout << "\n===== Per-image Reprojection Error =====\n";
std::cout << std::fixed << std::setprecision(6);

for (size_t i = 0; i < objectPoints.size(); ++i) {

    // 计算理论投影点
    std::vector<cv::Point2f> projectedPoints;

    cv::projectPoints(
        objectPoints[i],
        rvecs[i],
        tvecs[i],
        cameraMatrix,
        distCoeffs,
        projectedPoints
    );

    // 计算所有角点的平方误差之和
    double squaredError = cv::norm(
        imagePoints[i],
        projectedPoints,
        cv::NORM_L2SQR
    );

    // 计算单张图片的 RMS 误差
    size_t n = imagePoints[i].size();
    double imageRMS = std::sqrt(squaredError / n);

    // 累计总体误差
    totalSquaredError += squaredError;
    totalPoints += n;

    // 输出终端结果
    std::cout << validImageNames[i]
              << " : " << imageRMS
              << " px\n";

    // 写入 CSV 文件
    csv << validImageNames[i] << ","
        << n << ","
        << std::fixed << std::setprecision(9)
        << imageRMS << "\n";
}

// 独立计算总体 RMS
double overallRMS = std::sqrt(
    totalSquaredError / totalPoints
);

csv.close();

std::cout << "\nTotal points: " << totalPoints << '\n';
std::cout << "Computed RMS: " << overallRMS << " px\n";
std::cout << "OpenCV RMS: " << rms << " px\n";
std::cout << "Saved: reprojection_errors.csv\n";

    return 0;
}
