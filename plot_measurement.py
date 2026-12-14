import csv
import numpy as np
import matplotlib.pyplot as plt

# 1. 创建6行9列的误差矩阵
errors = np.full((6, 9), np.nan)

# 2. 读取C++生成的CSV文件
with open("measurement_errors.csv", "r") as f:
    reader = csv.DictReader(f)

    for row in reader:
        point_id = int(row["ID"])
        error = float(row["Error"])

        x = point_id % 9
        y = point_id // 9

        errors[y, x] = error

# 3. 设置颜色映射
cmap = plt.get_cmap("YlOrRd").copy()
cmap.set_bad(color="lightgray")

# 4. 绘制热力图
fig, ax = plt.subplots(figsize=(12, 8))

heatmap = ax.imshow(
    errors,
    cmap=cmap,
    origin="upper",
    vmin=0
)

# 5. 添加每个角点的误差数值
for y in range(6):
    for x in range(9):

        value = errors[y, x]

        if np.isnan(value):
            text = "REF"
        else:
            text = f"{value:.4f}"

        ax.text(
            x, y, text,
            ha="center",
            va="center",
            fontsize=10
        )

# 6. 添加颜色标尺
fig.colorbar(
    heatmap,
    ax=ax,
    label="Position Error (squares)"
)

# 7. 设置图表格式
ax.set_title("Planar Measurement Error Heatmap")
ax.set_xlabel("Checkerboard Column")
ax.set_ylabel("Checkerboard Row")

ax.set_xticks(range(9))
ax.set_yticks(range(6))

plt.tight_layout()

# 8. 保存结果
plt.savefig(
    "measurement_heatmap.png",
    dpi=300
)

print("Test points:", np.count_nonzero(~np.isnan(errors)))
print("Mean error:", np.nanmean(errors))
print("RMSE:", np.sqrt(np.nanmean(errors ** 2)))
print("Max error:", np.nanmax(errors))

print("Saved: measurement_heatmap.png")

plt.close()
