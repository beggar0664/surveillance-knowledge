#!/bin/bash
# =====================================================================
# build.sh - MiniFFmpegPlayer 一键构建脚本 (Linux)
#
# 使用方法：
#   chmod +x build.sh
#   ./build.sh          (Release版)
#   ./build.sh debug    (Debug版)
# =====================================================================

set -e

BUILD_TYPE="Release"
if [ "$1" = "debug" ]; then
    BUILD_TYPE="Debug"
fi

echo "========================================="
echo "MiniFFmpegPlayer 构建"
echo "构建类型: ${BUILD_TYPE}"
echo "========================================="

# 检测依赖
MISSING=""
command -v cmake >/dev/null 2>&1 || MISSING="${MISSING} cmake"
command -v pkg-config >/dev/null 2>&1 || MISSING="${MISSING} pkg-config"

if [ -n "$MISSING" ]; then
    echo "缺少依赖：${MISSING}"
    echo ""
    echo "Ubuntu/Debian:  sudo apt install cmake pkg-config qtbase5-dev libavformat-dev libavcodec-dev libavutil-dev libswscale-dev"
    echo "CentOS/Fedora:  sudo dnf install cmake pkgconfig qt5-qtbase-devel ffmpeg-devel"
    exit 1
fi

# 检查FFmpeg
pkg-config --exists libavformat libavcodec libavutil libswscale || {
    echo "FFmpeg 未安装或 pkg-config 找不到"
    echo "Ubuntu/Debian:  sudo apt install libavformat-dev libavcodec-dev libavutil-dev libswscale-dev"
    echo "CentOS/Fedora:  sudo dnf install ffmpeg-devel"
    exit 1
}

# 创建构建目录
mkdir -p build
cd build

echo ""
echo "[1/2] 配置CMake..."
cmake -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" ..

echo ""
echo "[2/2] 编译中..."
cmake --build . --config "${BUILD_TYPE}" -j$(nproc)

echo ""
echo "========================================="
echo "构建成功！"
echo "可执行文件：build/MiniFFmpegPlayer"
echo "========================================="

# 询问是否运行
read -p "是否立即运行？(y/N) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    ./MiniFFmpegPlayer
fi

cd ..