#include "VideoWidget.h"
#include <QPainter>
#include <QDebug>

VideoWidget::VideoWidget(QWidget *parent)
    : QWidget(parent)
{
    // 设置窗口背景为黑色（没画面时显示黑底，好看一点）
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(320, 240);
}

void VideoWidget::updateFrame(const QImage &image)
{
    if (image.isNull()) return;

    // 加锁，防止主线程在 paintEvent 里读到一半被覆盖
    QMutexLocker locker(&m_mutex);
    m_image = image;

    // 通知Qt："窗口需要重绘啦！" → Qt会在主线程调用 paintEvent
    update();
}

void VideoWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);

    // 加锁，防止子线程在 updateFrame 里写到一半被读到
    QMutexLocker locker(&m_mutex);

    if (m_image.isNull()) {
        // 没有画面 → 画个黑底
        painter.fillRect(rect(), Qt::black);
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "等待视频流...");
        return;
    }

    /*
     * 画面缩放逻辑：
     *
     * 原始画面可能是 1920x1080，但窗口可能只有 640x360。
     * Qt handle 两种缩放模式：
     *   Qt::KeepAspectRatio  → 保持比例，留黑边（推荐）
     *   Qt::IgnoreAspectRatio → 拉伸填满，画面变形
     */
    if (m_keepAspectRatio) {
        // 保持宽高比缩放
        QImage scaled = m_image.scaled(size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        // 居中绘制
        int x = (width()  - scaled.width())  / 2;
        int y = (height() - scaled.height()) / 2;
        painter.fillRect(rect(), Qt::black);
        painter.drawImage(x, y, scaled);
    } else {
        // 拉伸填满
        QImage scaled = m_image.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        painter.drawImage(0, 0, scaled);
    }
}