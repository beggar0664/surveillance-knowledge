# 安防监控音视频学习仓库

> 学习安防监控领域的通用知识点，包括音视频传输协议、封装格式等

## 📚 知识体系

`
surveillance-knowledge/
├── 01-音视频基础/        # 音视频基础知识
├── 02-传输协议/          # 主流传输协议
├── 03-封装格式/          # 视频封装格式
├── 04-实际应用/          # 实战案例
└── demos/               # 示例代码
`

## 📖 内容目录

### 01-音视频基础
- [音频编码](./docs/01-音视频基础/音频编码.md) - AAC、G711等音频编码格式
- [视频编码](./docs/01-音视频基础/视频编码.md) - H.264、H.265、SVAC等视频编码格式

### 02-传输协议
- [RTSP](./docs/02-传输协议/RTSP.md) - 实时流协议，用于音视频流拉取
- [ONVIF](./docs/02-传输协议/ONVIF.md) - 开放网络视频接口标准
- [GB28181](./docs/02-传输协议/GB28181.md) - 国家标准监控联网系统协议
- [WebRTC](./docs/02-传输协议/WebRTC.md) - 实时通信协议

### 03-封装格式
- [PS/TS](./docs/03-封装格式/PS-TS.md) - PS封装和TS流
- [MP4](./docs/03-封装格式/MP4.md) - MP4封装格式
- [FLV](./docs/03-封装格式/FLV.md) - FLV封装格式

### 04-实际应用
- [rtsp-player-mini](./demos/rtsp-player-mini/) - 最小化FFmpeg RTSP播放器，基于Qt实现
  - [案例分析](./demos/rtsp-player-mini/案例分析.md) - 核心代码解析和实战要点

## 🚀 快速开始

### 克隆仓库
`ash
git clone https://github.com/beggar0664/surveillance-knowledge.git
`

### 学习路线
1. 先了解音视频基础（编码格式）
2. 学习传输协议（RTSP为主）
3. 掌握封装格式（PS/TS）
4. 实战应用

## 📝 如何贡献
- 欢迎提交 Issue 和 PR
- 纠错请提交 PR 或评论
- 优质内容将被合并

## 📄 License
MIT License
