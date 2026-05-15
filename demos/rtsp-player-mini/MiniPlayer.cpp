#include "MiniPlayer.h"
#include <QDebug>
#include <QThread>

// =====================================================================
// 中断回调：FFmpeg在阻塞操作期间会周期性调用此函数
//        返回1（非0）= 中断当前操作；返回0 = 继续等待
//        这是解决"停止按钮反应慢"的核心：让 av_read_frame() 不再傻等
// =====================================================================

int MiniPlayer::interruptCallback(void *opaque)
{
    MiniPlayer *player = static_cast<MiniPlayer *>(opaque);
    return !player->m_bPlaying.load();  // true(1) = 停止播放中 → 中断
}

// =====================================================================
// 构造函数：只做变量初始化，啥也不打开
// =====================================================================

MiniPlayer::MiniPlayer(QObject *parent)
    : QThread(parent)
    // 所有指针初始为 nullptr —— 安全规则：没分配就是空
    , m_pFormatCtx(nullptr)
    , m_pCodecCtx(nullptr)
    , m_pFrame(nullptr)
    , m_pFrameRGB(nullptr)
    , m_pPacket(nullptr)
    , m_pSwsCtx(nullptr)
    , m_pBuffer(nullptr)
    // 播放参数初始为0
    , m_videoIndex(-1)
    , m_videoWidth(0)
    , m_videoHeight(0)
    , m_fps(0)
    // 控制变量
    , m_bPlaying(false)
{
    /*
     * 注册FFmpeg的所有组件（编码器、解码器、封装器、解封装器...）
     *
     * 厨房类比：去仓库把所有厨具工具都登记一遍
     * 不登记的话，后面调用 avformat_open_input() 会找不到工具
     *
     * 注意：av_register_all() 在FFmpeg 4.0+中已废弃，但为了兼容老版本保留
     */
#if LIBAVFORMAT_VERSION_INT < AV_VERSION_INT(58, 9, 100)
    av_register_all();
#endif
    avformat_network_init();  // 初始化网络模块（RTSP需要网络）
}

// =====================================================================
// 析构函数：确保停止播放，释放所有资源
// =====================================================================

MiniPlayer::~MiniPlayer()
{
    stopPlay();
    avformat_network_deinit();  // 关闭网络模块
}

// =====================================================================
// 公开接口
// =====================================================================

void MiniPlayer::setUrl(const QString &url)
{
    m_url = url;
}

void MiniPlayer::startPlay()
{
    if (isRunning()) {
        qWarning() << "已经在播放中";
        return;
    }
    if (m_url.isEmpty()) {
        emit errorOccurred("RTSP地址为空");
        return;
    }
    m_bPlaying = true;
    start();  // QThread::start() → 在新线程里调用 run()
}

void MiniPlayer::stopPlay()
{
    m_bPlaying = false;

    // interrupt_callback 会让 av_read_frame() 在几百毫秒内返回
    // 所以这里不用等太久，500ms 足够
    if (isRunning()) {
        wait(500);
        if (isRunning()) {
            terminate();   // 兜底：如果还是没退出，强制终止
            wait();
        }
    }
}

// =====================================================================
// run() - 线程入口，也是播放的主逻辑
// =====================================================================

void MiniPlayer::run()
{
    emit statusChanged("正在连接...");

    // ===== 第1步：连接RTSP流 =====
    if (!step1_Connect()) {
        emit errorOccurred("连接RTSP流失败");
        cleanup();
        return;
    }

    emit statusChanged("连接成功，正在初始化解码器...");

    // ===== 第2步：打开解码器 =====
    if (!step2_OpenDecoder()) {
        emit errorOccurred("打开解码器失败");
        cleanup();
        return;
    }

    emit statusChanged(QString("播放中 - %1 %2x%3 @ %4fps")
                       .arg(m_codecName)
                       .arg(m_videoWidth).arg(m_videoHeight)
                       .arg(m_fps));

    // ===== 第3步：循环读帧解码 =====
    // 这个循环会一直跑，直到 stopPlay() 被调用
    step3_DecodeLoop();

    // ===== 播放结束，清理 =====
    cleanup();
    emit statusChanged("播放已停止");
}

// =====================================================================
// 第1步：连接RTSP流
//
// 做的事：
//   1. 创建一个"连接对象"（AVFormatContext）
//   2. 设置连接参数（TCP模式、超时时间）
//   3. 连接到RTSP服务器
//   4. 读取流信息（分辨率、编码等）
//
// 厨房类比：
//   走进餐厅 → 找到座位 → 看菜单 → 了解菜品信息
// =====================================================================

bool MiniPlayer::step1_Connect()
{
    int ret;

    // ---- 1.1 创建连接对象 ----
    m_pFormatCtx = avformat_alloc_context();
    if (!m_pFormatCtx) {
        emit errorOccurred("创建AVFormatContext失败");
        return false;
    }

    // ---- 1.1b 设置中断回调：让停止按钮能即时生效 ----
    // 原理：FFmpeg 在 av_read_frame()、avformat_open_input() 等阻塞操作中
    //       会周期性调用这个回调。返回非0就中断当前操作
    m_pFormatCtx->interrupt_callback.callback = interruptCallback;
    m_pFormatCtx->interrupt_callback.opaque = this;

    // ---- 1.2 设置连接参数 ----
    AVDictionary *opts = nullptr;

    // TCP模式：适合监控场景，不丢包
    // UDP模式：延迟更低，但可能丢包，适合直播
    av_dict_set(&opts, "rtsp_transport", "tcp", 0);

    // 超时时间：单位微秒（1秒 = 1,000,000 微秒）
    // 这里设置5秒超时，太短容易连不上（摄像头启动慢）
    // 太长又会让用户等得着急
    av_dict_set(&opts, "stimeout", "5000000", 0);

    // ---- 1.3 连接RTSP服务器 ----
    // 这个函数会做 RTSP OPTIONS → DESCRIBE 等协议交互
    // 如果成功，m_pFormatCtx 里就有了流的信息
    ret = avformat_open_input(&m_pFormatCtx,
                               m_url.toStdString().c_str(),
                               nullptr,   // 格式（null = 自动检测）
                               &opts);    // 参数

    // opts 用完要释放（avformat_open_input 会修改它）
    av_dict_free(&opts);

    if (ret < 0) {
        // av_strerror：把错误码翻译成人话
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        emit errorOccurred(QString("打开流失败: %1").arg(errbuf));
        return false;
    }

    // ---- 1.4 读取流信息 ----
    // 这个函数会：
    //   - 探测码流的编码格式（H.264? H.265?）
    //   - 探测分辨率、帧率
    //   - 提取 SPS/PPS (H.264) 或 VPS/SPS/PPS (H.265)
    ret = avformat_find_stream_info(m_pFormatCtx, nullptr);
    if (ret < 0) {
        emit errorOccurred("获取流信息失败");
        return false;
    }

    // ---- 1.5 打印流信息 ----
    // 调试用：看看到底拿到了什么流
    qDebug() << "==============================";
    qDebug() << "RTSP流信息:";
    qDebug() << "  流数量:" << m_pFormatCtx->nb_streams;
    for (unsigned int i = 0; i < m_pFormatCtx->nb_streams; i++) {
        AVCodecParameters *par = m_pFormatCtx->streams[i]->codecpar;
        qDebug() << "  流" << i << ":"
                 << av_get_media_type_string(par->codec_type)  // 视频/音频
                 << avcodec_get_name(par->codec_id);           // H264/H265/...
    }
    qDebug() << "==============================";

    return true;
}

// =====================================================================
// 第2步：找到视频流，打开解码器
//
// 做的事：
//   1. 从所有流中找到视频流
//   2. 找到对应的解码器
//   3. 创建解码器上下文，配置参数
//   4. 打开解码器
//   5. 记录视频参数（分辨率、编码格式等）
//
// 厨房类比：
//   从菜单里找到主食 → 找到会做这个主食的厨师 → 把炉灶点起来
// =====================================================================

bool MiniPlayer::step2_OpenDecoder()
{
    // ---- 2.1 找到视频流 ----
    // 一个RTSP连接可能有多个流（视频1、视频2、音频...）
    // 我们只关心视频流
    m_videoIndex = -1;
    for (unsigned int i = 0; i < m_pFormatCtx->nb_streams; i++) {
        if (m_pFormatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            m_videoIndex = i;
            break;
        }
    }

    if (m_videoIndex < 0) {
        emit errorOccurred("没有找到视频流！");
        return false;
    }

    // ---- 2.2 获取编码参数 ----
    AVCodecParameters *codecPar = m_pFormatCtx->streams[m_videoIndex]->codecpar;

    // 编码格式：H.264 / H.265 / MJPEG ...
    AVCodecID codecId = codecPar->codec_id;
    m_codecName = avcodec_get_name(codecId);

    // 分辨率
    m_videoWidth  = codecPar->width;
    m_videoHeight = codecPar->height;

    // 帧率（AVRational 是分数，num/den = 帧率）
    // 例如 num=25, den=1 → 25fps
    // 例如 num=30000, den=1001 → 29.97fps
    AVRational fpsRational = m_pFormatCtx->streams[m_videoIndex]->avg_frame_rate;
    m_fps = fpsRational.num / fpsRational.den;  // 取整
    if (m_fps <= 0) m_fps = 25;  // 保底25fps

    // ---- 2.3 找到解码器 ----
    // FFmpeg根据编码格式自动找到对应的解码器
    // 这里只用硬件无关的，不用硬件加速
    const AVCodec *decoder = avcodec_find_decoder(codecId);
    if (!decoder) {
        emit errorOccurred(QString("找不到解码器: %1").arg(m_codecName));
        return false;
    }

    // ---- 2.4 创建解码器上下文 ----
    // 解码器上下文 = 解码器 + 配置参数
    // 好比：炉灶 = 灶台 + 火力设置
    m_pCodecCtx = avcodec_alloc_context3(decoder);
    if (!m_pCodecCtx) {
        emit errorOccurred("创建解码器上下文失败");
        return false;
    }

    // 把从RTSP流获取的参数复制到解码器上下文
    // 包括：编码格式、分辨率、extradata（SPS/PPS）等
    avcodec_parameters_to_context(m_pCodecCtx, codecPar);

    // ---- 2.5 打开解码器 ----
    int ret = avcodec_open2(m_pCodecCtx, decoder, nullptr);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        emit errorOccurred(QString("打开解码器失败: %1").arg(errbuf));
        return false;
    }

    // ---- 2.6 准备帧内存 ----
    // m_pFrame：存放解码后的YUV帧
    // m_pFrameRGB：存放转换后的RGB帧
    // m_pPacket：存放从网络读到的压缩包
    m_pFrame    = av_frame_alloc();
    m_pFrameRGB = av_frame_alloc();
    m_pPacket   = av_packet_alloc();

    if (!m_pFrame || !m_pFrameRGB || !m_pPacket) {
        emit errorOccurred("分配帧内存失败");
        return false;
    }

    // RGB帧的大小计算
    int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24,  // RGB24格式
                                             m_videoWidth, m_videoHeight,
                                             1);  // 内存对齐
    m_pBuffer = (uint8_t *)av_malloc(numBytes);

    if (!m_pBuffer) {
        emit errorOccurred("分配RGB缓冲失败");
        return false;
    }

    // 告诉 m_pFrameRGB 它的数据在哪、是什么格式
    av_image_fill_arrays(m_pFrameRGB->data,      // 数据指针数组
                         m_pFrameRGB->linesize,   // 每行字节数
                         m_pBuffer,               // 数据在哪
                         AV_PIX_FMT_RGB24,        // 格式
                         m_videoWidth, m_videoHeight,
                         1);                       // 对齐

    qDebug() << "解码器初始化成功:"
             << m_codecName
             << m_videoWidth << "x" << m_videoHeight
             << m_fps << "fps";

    return true;
}

// =====================================================================
// 第3步：循环读帧解码（核心！）
//
// 做的事：
//   每循环一次 = 处理一帧
//   循环内部：读 → 解码 → 转RGB → 发信号 → 再读 → ...
//
// 这个是性能热点，每秒钟要跑25-30次（帧率那么多次）
// =====================================================================

void MiniPlayer::step3_DecodeLoop()
{
    int frameCount = 0;        // 收到的帧总数
    int decodeErrorCount = 0;  // 解码失败次数

    while (m_bPlaying) {

        // ---- 3.1 从网络读一个压缩包 ----
        // av_read_frame 会阻塞，直到收到数据或出错
        int ret = av_read_frame(m_pFormatCtx, m_pPacket);
        if (ret < 0) {
            // 读不到数据了 → 流结束了或网络断了
            if (ret == AVERROR_EOF) {
                emit statusChanged("流已结束");
            } else {
                char errbuf[128];
                av_strerror(ret, errbuf, sizeof(errbuf));
                emit errorOccurred(QString("读取帧失败: %1").arg(errbuf));
            }
            break;
        }

        // ---- 3.2 只处理视频帧 ----
        // 一个RTSP连接可能有音频流，我们不管它
        if (m_pPacket->stream_index != m_videoIndex) {
            av_packet_unref(m_pPacket);  // 跳过
            continue;
        }

        // ---- 3.3 解码 ----
        // 发送压缩包给解码器
        ret = avcodec_send_packet(m_pCodecCtx, m_pPacket);
        if (ret < 0) {
            decodeErrorCount++;
            av_packet_unref(m_pPacket);
            continue;  // 解码失败，跳过这帧
        }

        // 接收解码后的帧
        ret = avcodec_receive_frame(m_pCodecCtx, m_pFrame);
        if (ret == AVERROR(EAGAIN)) {
            // 解码器说"数据不够，再给我点"
            // 正常情况，下一轮再试
            av_packet_unref(m_pPacket);
            continue;
        }
        if (ret < 0) {
            decodeErrorCount++;
            av_packet_unref(m_pPacket);
            continue;
        }

        // ---- 3.4 YUV转RGB ----
        // QImage 只认 RGB，不认 YUV
        QImage rgbImage = step4_ConvertToRGB(m_pFrame);

        // ---- 3.5 发给UI显示 ----
        if (!rgbImage.isNull()) {
            emit newFrame(rgbImage);
            frameCount++;
        }

        // ---- 3.6 释放压缩包 ----
        // 解码完了，压缩包可以扔了
        av_packet_unref(m_pPacket);
    }

    qDebug() << "解码循环结束。共解码" << frameCount << "帧，"
             << decodeErrorCount << "次错误";
}

// =====================================================================
// 第4步：YUV → RGB 转换
//
// YUV是什么？
//   人眼对亮度敏感，对颜色没那么敏感。
//   所以视频传输时把 亮度(Y) 和 颜色差(UV) 分开，
//   亮度传全分辨率，颜色传一半分辨率（4:2:0采样），
//   这样数据量比RGB少了50%，画质几乎看不出区别。
//
// 转换工具：SwsContext（FFmpeg的swscale库）
//   这就是个"格式转换器"：YUV420P → RGB24
//
// 厨房类比：
//   YUV = 半成品食材（分离的蛋黄蛋白）
//   RGB = 成品菜（煎好的蛋）
//   sws_scale = 厨师的手（把分离的蛋变成煎蛋）
// =====================================================================

QImage MiniPlayer::step4_ConvertToRGB(AVFrame *frame)
{
    // ---- 4.1 初始化转换器 ----
    // 只在第一次调用时创建，后面复用
    if (!m_pSwsCtx) {
        m_pSwsCtx = sws_getContext(
            frame->width,              // 源宽度
            frame->height,             // 源高度
            (AVPixelFormat)frame->format,  // 源格式（YUV420P）
            m_videoWidth,              // 目标宽度
            m_videoHeight,             // 目标高度
            AV_PIX_FMT_RGB24,          // 目标格式（RGB24）
            SWS_BILINEAR,              // 缩放算法：双线性（速度和质量均衡）
            nullptr, nullptr, nullptr
        );

        if (!m_pSwsCtx) {
            qWarning() << "创建SwsContext失败";
            return QImage();
        }
    }

    // ---- 4.2 执行转换 ----
    sws_scale(m_pSwsCtx,
              frame->data,     // 源数据（YUV数据的三个平面）
              frame->linesize, // 源每行字节数
              0,               // 从第0行开始
              frame->height,   // 源高度
              m_pFrameRGB->data,     // 目标数据（RGB）
              m_pFrameRGB->linesize); // 目标每行字节数

    // ---- 4.3 转成QImage ----
    // m_pFrameRGB->data[0] 就是转换后的RGB数据
    // QImage 会复制一份数据，所以外部释放m_pBuffer不影响QImage
    QImage image(m_pFrameRGB->data[0],
                 m_videoWidth,
                 m_videoHeight,
                 QImage::Format_RGB888);

    // 返回 copy，确保数据不依赖 m_pBuffer 的生命周期
    return image.copy();
}

// =====================================================================
// 清理所有资源
//
// 重要：创建顺序和释放顺序通常是反过来的
//   创建：format → decoder → frame → buffer
//   释放：buffer → frame → decoder → format
// =====================================================================

void MiniPlayer::cleanup()
{
    // 释放顺序：后创建的先释放

    if (m_pSwsCtx) {
        sws_freeContext(m_pSwsCtx);
        m_pSwsCtx = nullptr;
    }

    if (m_pBuffer) {
        av_free(m_pBuffer);
        m_pBuffer = nullptr;
    }

    if (m_pFrameRGB) {
        av_frame_free(&m_pFrameRGB);
    }

    if (m_pFrame) {
        av_frame_free(&m_pFrame);
    }

    if (m_pPacket) {
        av_packet_free(&m_pPacket);
    }

    if (m_pCodecCtx) {
        avcodec_free_context(&m_pCodecCtx);
    }

    if (m_pFormatCtx) {
        avformat_close_input(&m_pFormatCtx);
    }
}