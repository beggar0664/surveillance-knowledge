#ifndef MINIPLAYER_H
#define MINIPLAYER_H

#include <QThread>
#include <QString>
#include <QImage>
#include <atomic>

// FFmpeg头文件
// extern "C" 告诉编译器：这些是C语言的头文件，别用C++的命名规则去找
// 因为FFmpeg是C语言写的，C++直接include会找不到符号
extern "C" {
#include <libavformat/avformat.h>   // 封装/解封装（打开流、读帧）
#include <libavcodec/avcodec.h>     // 编解码
#include <libavutil/avutil.h>       // 工具函数
#include <libavutil/imgutils.h>     // 图像相关工具
#include <libswscale/swscale.h>     // 图像格式转换（YUV→RGB）
}

/**
 * MiniPlayer - 最简单的RTSP播放器
 *
 * 做的事：打开RTSP流 → 循环读帧 → 解码 → 转RGB → 发信号给UI显示
 *
 * 工作原理（5步流水线）：
 *
 *   ┌──────────┐    ┌──────────┐    ┌──────────┐    ┌──────────┐    ┌──────────┐
 *   │ 第1步    │    │ 第2步    │    │ 第3步    │    │ 第4步    │    │ 第5步    │
 *   │ 连接RTSP │───▶│ 读数据包 │───▶│ 解码    │───▶│ YUV转RGB │───▶│ 发给UI  │
 *   │          │    │ AVPacket │    │ AVFrame  │    │ QImage   │    │ 显示    │
 *   └──────────┘    └──────────┘    └──────────┘    └──────────┘    └──────────┘
 *
 *   第1步: avformat_open_input()        → 连接RTSP服务器
 *   第2步: av_read_frame()              → 从网络读一个压缩包
 *   第3步: avcodec_send/receive_frame() → 把压缩包解压成一帧画面
 *   第4步: sws_scale()                  → 把YUV格式转成RGB格式
 *   第5步: emit newFrame()              → 通知UI显示
 *
 * 关键概念：
 *   AVPacket  = 压缩包（H.264/H.265编码数据，体积小）
 *   AVFrame   = 原始帧（解码后的YUV数据，体积大）
 *   YUV       = 视频原始色彩格式（亮度Y + 色差UV）
 *   RGB       = 显示器用的色彩格式
 *   sws_scale = YUV转RGB的工具
 */
class MiniPlayer : public QThread
{
    Q_OBJECT

public:
    explicit MiniPlayer(QObject *parent = nullptr);
    ~MiniPlayer();

    /**
     * @brief 设置RTSP地址
     * @param url 如 "rtsp://192.168.1.100:8550/streamch0"
     */
    void setUrl(const QString &url);

    /**
     * @brief 开始播放
     */
    void startPlay();

    /**
     * @brief 停止播放
     */
    void stopPlay();

    /**
     * @brief 获取视频宽度
     */
    int videoWidth() const { return m_videoWidth; }

    /**
     * @brief 获取视频高度
     */
    int videoHeight() const { return m_videoHeight; }

    /**
     * @brief 获取编码格式名称
     */
    QString codecName() const { return m_codecName; }

    /**
     * @brief 获取当前帧率
     */
    int fps() const { return m_fps; }

signals:
    /**
     * @brief 新的一帧准备好了
     * @param image RGB格式的画面
     *
     * 连接这个信号到 VideoWidget::updateFrame() 就能显示画面
     */
    void newFrame(const QImage &image);

    /**
     * @brief 播放状态变化
     * @param msg 状态信息
     */
    void statusChanged(const QString &msg);

    /**
     * @brief 出错了
     * @param error 错误信息
     */
    void errorOccurred(const QString &error);

protected:
    /**
     * @brief QThread的线程入口
     * 调用 startPlay() 后，run() 在子线程中执行
     */
    void run() override;

private:
    /**
     * @brief 中断回调——FFmpeg阻塞操作（av_read_frame等）会定期调用此函数
     *        返回1表示"中断！别等了"，返回0表示"继续等"
     *        这是解决"停止按钮反应慢"的关键
     */
    static int interruptCallback(void *opaque);

    /**
     * @brief 第1步：连接RTSP流
     * @return true成功 false失败
     */
    bool step1_Connect();

    /**
     * @brief 第2步：找到视频流并打开解码器
     * @return true成功 false失败
     */
    bool step2_OpenDecoder();

    /**
     * @brief 第3步：循环读帧解码
     *        这是主循环，直到 stopPlay() 才退出
     */
    void step3_DecodeLoop();

    /**
     * @brief 第4步：YUV转RGB
     * @param frame 解码后的YUV帧
     * @return RGB格式的QImage
     */
    QImage step4_ConvertToRGB(AVFrame *frame);

    /**
     * @brief 清理所有资源
     */
    void cleanup();

    // ========== FFmpeg变量 ==========
    // 这些是指针，初始都是nullptr
    // 什么时候分配？ → step1 和 step2 中
    // 什么时候释放？ → cleanup() 中

    AVFormatContext *m_pFormatCtx;    // 封装上下文：管理整个RTSP连接
    AVCodecContext  *m_pCodecCtx;    // 解码器上下文：管理解码过程
    AVFrame         *m_pFrame;       // 解码后的帧（YUV）
    AVFrame         *m_pFrameRGB;    // 转换后的帧（RGB）
    AVPacket        *m_pPacket;      // 从网络读到的压缩包
    SwsContext      *m_pSwsCtx;      // YUV→RGB转换器
    uint8_t         *m_pBuffer;      // RGB数据的内存缓冲区

    int              m_videoIndex;   // 视频流在所有流中的编号

    // ========== 播放参数 ==========
    int     m_videoWidth;            // 视频宽度
    int     m_videoHeight;           // 视频高度
    int     m_fps;                   // 帧率
    QString m_codecName;             // 编码格式名称

    // ========== 控制变量 ==========
    QString         m_url;           // RTSP地址
    std::atomic<bool> m_bPlaying;    // 是否正在播放（原子变量，线程安全）
};

#endif // MINIPLAYER_H