#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QWidget>
#include <QImage>
#include <QMutex>

/**
 * VideoWidget - 最简单的视频显示窗口
 *
 * 啥也不干，就干一件事：
 *   收到一帧 QImage → 画到窗口上
 *
 * 为什么需要这个类？
 *   Qt的图片显示用的是QPainter，
 *   在多线程环境下，直接用QLabel::setPixmap会在主线程和子线程之间打架。
 *   这个类的 updateFrame() 是线程安全的。
 *   实际绘制在 paintEvent 里完成，paintEvent 只在主线程执行。
 */
class VideoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VideoWidget(QWidget *parent = nullptr);

    /**
     * @brief 更新画面
     * @param image 要显示的画面
     *
     * 调用时机：解码线程中，每解码出一帧就调用
     * 线程安全：是的，可以在子线程中调用
     */
    void updateFrame(const QImage &image);

protected:
    /**
     * @brief Qt的绘图事件
     *
     * 当窗口需要重绘时，Qt自动调用这个函数。
     * 我们在里面画最新的一帧。
     */
    void paintEvent(QPaintEvent *event) override;

private:
    QImage  m_image;    // 当前要显示的帧
    QMutex  m_mutex;    // 线程锁（防止读一半被覆盖）

    // 画面缩放模式
    bool    m_keepAspectRatio = true;  // 是否保持宽高比
};

#endif // VIDEOWIDGET_H