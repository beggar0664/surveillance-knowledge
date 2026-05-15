# =====================================================================
# CMakeLists.txt - MiniFFmpegPlayer 构建文件
#
# 环境：
#   Qt:     E:\tool\installer_pkg\Qt5.15.2\5.15.2\msvc2019  (32位 MSVC)
#   FFmpeg: E:\code\QT_PRJ\PRO\demo\Demo_RtspPlayer\3rdparty\ffmpeg-n5.1-latest-win32-gpl-shared-5.1
#   VS:     E:\tool\Visual Studio\Community
#
# 编译：双击 build.bat，或命令行：
#   cmake -B build -G "Visual Studio 18 2026" -A Win32 \
#       -DCMAKE_PREFIX_PATH="E:/tool/installer_pkg/Qt5.15.2/5.15.2/msvc2019" \
#       -DFFMPEG_DIR="E:/code/QT_PRJ/PRO/demo/Demo_RtspPlayer/3rdparty/ffmpeg-n5.1-latest-win32-gpl-shared-5.1"
#   cmake --build build --config Release
# =====================================================================

cmake_minimum_required(VERSION 3.16)
project(MiniFFmpegPlayer VERSION 1.0 LANGUAGES CXX)

# ========== Qt5 ==========
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui)

# ========== FFmpeg ==========
find_path(FFMPEG_INCLUDE_DIR libavformat/avformat.h
    PATHS ${FFMPEG_DIR}/include
    NO_DEFAULT_PATH
)

find_library(AVFORMAT_LIBRARY NAMES avformat     PATHS ${FFMPEG_DIR}/lib NO_DEFAULT_PATH)
find_library(AVCODEC_LIBRARY  NAMES avcodec     PATHS ${FFMPEG_DIR}/lib NO_DEFAULT_PATH)
find_library(AVUTIL_LIBRARY  NAMES avutil      PATHS ${FFMPEG_DIR}/lib NO_DEFAULT_PATH)
find_library(SWSCALE_LIBRARY NAMES swscale     PATHS ${FFMPEG_DIR}/lib NO_DEFAULT_PATH)

if (AVFORMAT_LIBRARY AND AVCODEC_LIBRARY AND AVUTIL_LIBRARY AND SWSCALE_LIBRARY)
    set(FFMPEG_LIBRARIES
        ${AVFORMAT_LIBRARY}
        ${AVCODEC_LIBRARY}
        ${AVUTIL_LIBRARY}
        ${SWSCALE_LIBRARY}
    )
    set(FFMPEG_INCLUDE_DIRS ${FFMPEG_INCLUDE_DIR})
    set(FFMPEG_FOUND TRUE)
    message(STATUS "FFmpeg found:")
    message(STATUS "  avformat: ${AVFORMAT_LIBRARY}")
    message(STATUS "  avcodec:  ${AVCODEC_LIBRARY}")
    message(STATUS "  avutil:   ${AVUTIL_LIBRARY}")
    message(STATUS "  swscale:  ${SWSCALE_LIBRARY}")
else()
    message(FATAL_ERROR "FFmpeg not found! Set -DFFMPEG_DIR=path")
endif()

# ========== 源文件 ==========
set(SOURCES
    main.cpp
    MiniPlayer.cpp
    VideoWidget.cpp
)
set(HEADERS
    MiniPlayer.h
    VideoWidget.h
)

# ========== Qt MOC 自动处理（必须放在 add_executable 之前）==========
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ========== 可执行文件 ==========
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# ========== 链接 ==========
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core
    Qt5::Widgets
    Qt5::Gui
    ${FFMPEG_LIBRARIES}
)

# 包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
    ${FFMPEG_INCLUDE_DIRS}
)

# C++ 标准
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_11)

# ========== MSVC 编译选项 ==========
if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W3        # 警告级别3
        /utf-8     # UTF-8源码
    )

    # GUI 程序，不显示控制台窗口
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )

    # 复制 FFmpeg DLL 到输出目录
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FFMPEG_DIR}/bin/avcodec-59.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FFMPEG_DIR}/bin/avformat-59.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FFMPEG_DIR}/bin/avutil-57.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FFMPEG_DIR}/bin/swscale-6.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FFMPEG_DIR}/bin/swresample-4.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMENT "Copying FFmpeg DLLs"
    )

    # 复制 Qt DLL
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_DIR}/bin/Qt5Core.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_DIR}/bin/Qt5Gui.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_DIR}/bin/Qt5Widgets.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_DIR}/bin/Qt5Svg.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/"
        COMMENT "Copying Qt DLLs"
    )

    # 复制 Qt platforms 插件（必备，否则报 "no Qt platform plugin"）
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_DIR}/plugins/platforms/qwindows.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms/"
        COMMENT "Copying Qt platforms plugin"
    )
endif()

message(STATUS "=========================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "C++ std: C++11")
message(STATUS "Qt: ${Qt5_VERSION}")
message(STATUS "Generator: ${CMAKE_GENERATOR}")
message(STATUS "=========================================")
