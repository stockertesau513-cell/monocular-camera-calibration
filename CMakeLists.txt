cmake_minimum_required(VERSION 3.16)

project(cam_calib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    calib3d
)

add_executable(corners main.cpp)

target_include_directories(corners PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(corners PRIVATE
    ${OpenCV_LIBS}
)
# 畸变校正程序
add_executable(undistort undistort.cpp)

target_include_directories(undistort PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(undistort PRIVATE
    ${OpenCV_LIBS}
)
# 平面尺寸测量程序
add_executable(measure measure.cpp)

target_include_directories(measure PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(measure PRIVATE
    ${OpenCV_LIBS}
)
