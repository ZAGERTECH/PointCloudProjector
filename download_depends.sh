#!/bin/bash

# 配置变量
URL="https://github.com/ZAGERTECH/PointCloudProjector/releases/download/Release.260412/depends.ver.260412.zip"
ZIP_NAME="depends.ver.260412.zip"
TARGET_DIR="depends"
TEMP_DIR="temp_unzip_dir"

# 1. 创建目标目录
mkdir -p "$TARGET_DIR"

# 2. 下载文件
echo "正在下载 $ZIP_NAME ..."
curl -L -o "$ZIP_NAME" "$URL"

# 3. 解压缩到临时文件夹
echo "正在解压..."
mkdir -p "$TEMP_DIR"
unzip -q "$ZIP_NAME" -d "$TEMP_DIR"

# 4. 将需要的文件夹移动到 depends 目录
echo "提取需要的文件夹到 $TARGET_DIR ..."
FOLDERS=("eigen-3.3.8" "nlohmann" "opencv" "rs_driver" "WpdPack_4_1_2")

for folder in "${FOLDERS[@]}"; do
    # 使用 find 寻找解压后的对应文件夹并移动
    FOUND_PATH=$(find "$TEMP_DIR" -type d -name "$folder" | head -n 1)
    if [ -n "$FOUND_PATH" ]; then
        cp -r "$FOUND_PATH" "$TARGET_DIR/"
        echo "已提取: $folder"
    else
        echo "警告: 在压缩包中未找到 $folder"
    fi
done

# 5. 清理临时文件
echo "清理临时文件..."
rm -rf "$TEMP_DIR"
rm "$ZIP_NAME"

echo "完成！"