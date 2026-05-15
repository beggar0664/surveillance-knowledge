#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QGroupBox>

#include "MiniPlayer.h"
#include "VideoWidget.h"

/**
 * MainWindow - 演示窗口
 *
 * 布局：
 *   ┌────────────────────────────────┐
 *   │  [输入框: RTSP地址           ]  │
 *   │  [播放按钮] [停止按钮]          │
 *   │  [状态标签]                    │
 *   ├────────────────────────────────┤
 *   │                                │
 *   │        视频显示区域              │
 *   │        (VideoWidget)           │
 *   │                                │
 *   └────────────────────────────────┘
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
        , m_player(new MiniPlayer(this))
    {
        setupUi();

        // 连接信号
        connect(m_player, &MiniPlayer::newFrame, m_videoWidget, &VideoWidget::updateFrame);
        connect(m_player, &MiniPlayer::statusChanged, this, &MainWindow::onStatusChanged);
        connect(m_player, &MiniPlayer::errorOccurred, this, &MainWindow::onErrorOccurred);

        // 设置默认RTSP地址（改成你自己的）
        ui.editUrl->setText("rtsp://192.168.1.100:8550/streamch0");
    }

private slots:
    void onBtnPlayClicked()
    {
        QString url = ui.editUrl->text().trimmed();
        if (url.isEmpty()) {
            QMessageBox::warning(this, "提示", "请输入RTSP地址");
            return;
        }

        m_player->setUrl(url);
        m_player->startPlay();

        ui.btnPlay->setEnabled(false);
        ui.btnStop->setEnabled(true);
    }

    void onBtnStopClicked()
    {
        m_player->stopPlay();

        ui.btnPlay->setEnabled(true);
        ui.btnStop->setEnabled(false);
    }

    void onStatusChanged(const QString &msg)
    {
        ui.labelStatus->setText(msg);
    }

    void onErrorOccurred(const QString &error)
    {
        ui.btnPlay->setEnabled(true);
        ui.btnStop->setEnabled(false);
        QMessageBox::critical(this, "播放错误", error);
    }

private:
    void setupUi()
    {
        setWindowTitle("最简FFmpeg播放器 - 学习用");
        resize(800, 600);

        QWidget *central = new QWidget(this);
        QVBoxLayout *mainLayout = new QVBoxLayout(central);

        // ---- 输入区 ----
        QGroupBox *groupInput = new QGroupBox("RTSP地址", this);
        QHBoxLayout *layoutInput = new QHBoxLayout(groupInput);

        ui.editUrl = new QLineEdit(this);
        ui.editUrl->setPlaceholderText("rtsp://192.168.1.100:8550/streamch0");
        layoutInput->addWidget(ui.editUrl);

        ui.btnPlay = new QPushButton("播放", this);
        ui.btnStop = new QPushButton("停止", this);
        ui.btnStop->setEnabled(false);

        connect(ui.btnPlay, &QPushButton::clicked, this, &MainWindow::onBtnPlayClicked);
        connect(ui.btnStop, &QPushButton::clicked, this, &MainWindow::onBtnStopClicked);

        layoutInput->addWidget(ui.btnPlay);
        layoutInput->addWidget(ui.btnStop);

        mainLayout->addWidget(groupInput);

        // ---- 状态区 ----
        ui.labelStatus = new QLabel("就绪", this);
        ui.labelStatus->setStyleSheet("QLabel { color: gray; }");
        mainLayout->addWidget(ui.labelStatus);

        // ---- 视频区 ----
        m_videoWidget = new VideoWidget(this);
        m_videoWidget->setStyleSheet("VideoWidget { background: black; }");
        mainLayout->addWidget(m_videoWidget, 1);

        setCentralWidget(central);
    }

    // UI元素
    struct {
        QLineEdit *editUrl;
        QPushButton *btnPlay;
        QPushButton *btnStop;
        QLabel *labelStatus;
    } ui;

    MiniPlayer *m_player;
    VideoWidget *m_videoWidget;
};

// MOC 必须：任何包含 Q_OBJECT 的 cpp 文件必须 include 对应的 moc 文件
#include "main.moc"

// =====================================================================
// main() - 程序入口
// =====================================================================

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 设置程序信息
    app.setApplicationName("MiniFFmpegPlayer");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("LearnRTSP");

    // 创建并显示主窗口
    MainWindow w;
    w.show();

    return app.exec();
}