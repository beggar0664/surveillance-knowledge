# RTSP 实时流协议

> Real Time Streaming Protocol，实时流协议，用于控制音视频流的播放、暂停、停止等操作

## 📌 什么是 RTSP

RTSP 是一种**网络控制协议**，用于在 IP 网络上实现**实时音视频流**的传输和控制。它由 RealNetworks 和 Netscape 提出，现由 IETF 维护（RFC 2326）。

**注意**：RTSP 本身**不传输音视频数据**，而是负责**控制**流媒体的播放。音视频数据通常通过 RTP（Real-time Transport Protocol）来传输。

## 🔄 RTSP 与其他协议的关系

`
RTSP（控制通道）
    ↓
RTP（音视频数据传输）
    ↓
RTCP（传输质量控制）
`

## 📋 RTSP 方法

| 方法 | 描述 | 示例 |
|------|------|------|
| OPTIONS | 获取支持的选项 | 获取服务器能力 |
| DESCRIBE | 获取媒体描述 | 获取 SDP 信息 |
| SETUP | 建立会话 | 指定传输方式（UDP/TCP） |
| PLAY | 开始播放 | 发送播放请求 |
| PAUSE | 暂停播放 | 临时停止流 |
| TEARDOWN | 关闭会话 | 结束播放并释放资源 |

## 🔗 RTSP URL 格式

`ash
rtsp://<服务器IP>:<端口>/<路径>
`

**示例**：
`ash
rtsp://192.168.1.100:554/live/stream1
rtsp://192.168.1.100:554/h264/ch1/main/av_stream
`

## 📝 RTSP 交互流程

`ash
# 1. OPTIONS - 获取服务器支持的方法
C->S:  OPTIONS rtsp://192.168.1.100:554/live/stream1 RTSP/1.0
       CSeq: 1

S->C:  RTSP/1.0 200 OK
       Public: OPTIONS, DESCRIBE, SETUP, PLAY, PAUSE, TEARDOWN

# 2. DESCRIBE - 获取媒体描述（SDP）
C->S:  DESCRIBE rtsp://192.168.1.100:554/live/stream1 RTSP/1.0
       CSeq: 2
       Accept: application/sdp

S->C:  RTSP/1.0 200 OK
       Content-Type: application/sdp
       Content-Length: ...
       
       v=0
       o=- 1234567890 1234567890 IN IP4 192.168.1.100
       s=Stream
       c=IN IP4 0.0.0.0
       t=0 0
       m=video 0 RTP/AVP 96
       a=rtpmap:96 H264/90000

# 3. SETUP - 建立会话
C->S:  SETUP rtsp://192.168.1.100:554/live/stream1/trackID=0 RTSP/1.0
       CSeq: 3
       Transport: RTP/AVP/TCP;unicast;interleaved=0-1

S->C:  RTSP/1.0 200 OK
       Session: 12345678
       Transport: RTP/AVP/TCP;unicast;interleaved=0-1

# 4. PLAY - 开始播放
C->S:  PLAY rtsp://192.168.1.100:554/live/stream1 RTSP/1.0
       CSeq: 4
       Session: 12345678
       Range: npt=0.000-

S->C:  RTSP/1.0 200 OK
       Session: 12345678

# 5. TEARDOWN - 结束会话
C->S:  TEARDOWN rtsp://192.168.1.100:554/live/stream1 RTSP/1.0
       CSeq: 5
       Session: 12345678

S->C:  RTSP/1.0 200 OK
`

## 🎯 RTSP 在安防监控中的应用

### 摄像头 RTSP URL 常见格式

| 品牌 | RTSP URL 示例 |
|------|---------------|
| 海康威视 | 
tsp://admin:password@192.168.1.64:554/h264/ch1/main/av_stream |
| 大华 | 
tsp://admin:password@192.168.1.64:554/cam/realmonitor?channel=1&subtype=0 |
| 宇视 | 
tsp://admin:admin@192.168.1.64:554/media/video1 |
| 华为 | 
tsp://admin:password@192.168.1.64:554/Streaming/Channels/101 |

### 传输模式

1. **UDP 模式**（传统）
   - 优点：延迟低
   - 缺点：网络波动时易丢包

2. **TCP 模式**（RTSP over TCP）
   - 优点：稳定，穿透性好
   - 缺点：延迟略高
   - 使用 interleaved=0-1 参数

3. **HTTP 模式**（RTSP over HTTP）
   - 优点：可穿透防火墙
   - 用于某些特殊网络环境

## 🔧 常用工具

| 工具 | 用途 |
|------|------|
| VLC | RTSP 流播放测试 |
| FFmpeg | 推拉流、转码 |
| Wireshark | 抓包分析 RTSP |
| Live555 | RTSP 服务器开发 |
| mediamtx | 轻量级 RTSP 服务器 |

## 📌 FFmpeg 拉 RTSP 流示例

`ash
# UDP 方式拉流
ffmpeg -i rtsp://192.168.1.100:554/live/stream1 -c copy output.ts

# TCP 方式拉流（更稳定）
ffmpeg -rtsp_transport tcp -i rtsp://192.168.1.100:554/live/stream1 -c copy output.ts

# 保存为 MP4
ffmpeg -rtsp_transport tcp -i rtsp://192.168.1.100:554/live/stream1 -c copy -f mp4 output.mp4

# 转发为 RTMP
ffmpeg -rtsp_transport tcp -i rtsp://192.168.1.100:554/live/stream1 -c copy -f flv rtmp://your-server/live/stream
`

## ⚠️ 常见问题

1. **RTSP 认证失败**
   - 检查用户名密码是否正确
   - 确认摄像头是否开启了 RTSP

2. **RTSP 流延迟高**
   - 尝试 TCP 模式
   - 降低编码参数（帧率、分辨率）

3. **RTSP 流断开**
   - 使用 FFmpeg 的 -reconnect 参数
   - 检查网络稳定性

## 📚 参考资料

- [RFC 2326 - RTSP 1.0](https://datatracker.ietf.org/doc/html/rfc2326)
- [RFC 7826 - RTSP 2.0](https://datatracker.ietf.org/doc/html/rfc7826)
- [H.264 RTSP 流分析](./../01-音视频基础/视频编码.md)

## 🔄 更新日志

| 日期 | 内容 |
|------|------|
| 2026-05-15 | 初始版本 |
