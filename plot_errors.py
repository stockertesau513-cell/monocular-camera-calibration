
import csv
import math
import matplotlib.pyplot as plt

# 1. 定义数据容器
names = []
errors = []
counts = []

# 2. 读取CSV文件
with open("reprojection_errors.csv", "r") as f:
    reader = csv.DictReader(f)

    for row in reader:
        names.append(row["Image"].replace(".jpg", ""))
        errors.append(float(row["RMS_px"]))
        counts.append(int(row["Corners"]))

# 3. 计算统计指标
mean_error = sum(errors) / len(errors)

overall_rms = math.sqrt(
    sum(n * e**2 for n, e in zip(counts, errors))
    / sum(counts)
)

max_error = max(errors)
min_error = min(errors)

# 4. 设置柱状图颜色
colors = ["steelblue"] * len(errors)
colors[errors.index(max_error)] = "tomato"
colors[errors.index(min_error)] = "seagreen"

# 5. 创建图表
fig, ax = plt.subplots(figsize=(12, 6))

bars = ax.bar(names, errors, color=colors)

# 6. 绘制总体RMS参考线
ax.axhline(
    overall_rms,
    color="orange",
    linestyle="--",
    label=f"Overall RMS: {overall_rms:.6f} px"
)

# 7. 标记每张图片的误差
ax.bar_label(bars, fmt="%.3f", fontsize=9, padding=3)

# 8. 设置图表格式
ax.set_title("Camera Calibration Reprojection Errors")
ax.set_xlabel("Calibration Images")
ax.set_ylabel("RMS Error (px)")
ax.set_ylim(0, max_error * 1.25)

ax.grid(axis="y", linestyle="--", alpha=0.3)
ax.legend()

plt.xticks(rotation=45)
plt.tight_layout()

# 9. 保存图表
plt.savefig("reprojection_errors.png", dpi=300)

# 10. 输出统计结果
print(f"Mean error: {mean_error:.6f} px")
print(f"Overall RMS: {overall_rms:.6f} px")
print(f"Max error: {max_error:.6f} px")
print(f"Min error: {min_error:.6f} px")
print("Saved: reprojection_errors.png")

plt.close()
