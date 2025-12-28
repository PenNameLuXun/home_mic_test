#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QAudioSource>
#include <QMediaDevices>
#include <QAudioDevice>
#include <QTimer>
#include <QMouseEvent>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QDebug>
#include <QMediaDevices>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

void enableMouseThrough(QWidget *w, bool enable)
{
#ifdef Q_OS_WIN
    HWND hwnd = (HWND)w->winId();

    LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);

    if (enable) {
        exStyle |= WS_EX_TRANSPARENT | WS_EX_LAYERED;
    } else {
        exStyle &= ~WS_EX_TRANSPARENT;
    }

    SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
#endif
}

class WaveWidget : public QWidget {
    Q_OBJECT

public:
    explicit WaveWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {


        // 关键：不进任务栏 + 置顶 + 无边框
        setWindowFlags(
            Qt::FramelessWindowHint |
            Qt::WindowStaysOnTopHint |
            Qt::Tool
            );

        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);

        // 默认麦克风
        QAudioDevice mic = QMediaDevices::defaultAudioInput();
        QList<QAudioDevice> lists = QMediaDevices::audioInputs();
        for(int i=0;i<lists.size();++i){
            auto one = lists[i];
            qDebug()<<"i="<<i<<"name = "<<one.description();
            if(one.description().contains("MIC-CM770")){
                mic = one;
                break;
            }
        }



        if(!mic.isNull())startAudio(mic);


        // QAudioFormat format;
        // format.setSampleRate(44100);
        // format.setChannelCount(1);
        // format.setSampleFormat(QAudioFormat::Int16);

        // audio = new QAudioSource(mic, format, this);
        // device = audio->start();

        // 刷新定时器
        QTimer *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &WaveWidget::updateData);
        timer->start(16); // ~60 FPS

        // 初始位置（按你原来的逻辑）
        QMetaObject::invokeMethod(this, [this]() {
                move(3840, 2160 - 1428);
                show();
                raise();

                auto rect = QRect();
                const auto screens = QGuiApplication::screens();

                for (QScreen *s : screens) {
                    qDebug() << "Screen:" << s->name()
                             << "Geometry:" << s->geometry()
                             << "Available:" << s->availableGeometry()
                             << "DPR:" << s->devicePixelRatio();

                    if(s->name().contains("VG270U P")){
                        rect = s->availableGeometry();
                    }
                }


                //setFixedSize(2560, 140);
                rect.setHeight(140);
                this->setGeometry(rect);
                enableMouseThrough(this, true);
            }, Qt::QueuedConnection);

        // connect(audio, &QAudioSource::stateChanged,
        //         this, [](QAudio::State state) {
        //             qDebug() << "Audio state:" << state;
        //         });


        auto mediaDevices = new QMediaDevices(this);
        connect(mediaDevices,
                &QMediaDevices::audioInputsChanged,
                this,
                [this]() {

                    QAudioDevice mic = findTargetMic();

                    if (!mic.isNull()) {
                        if (!audio) {
                            startAudio(mic);
                        }
                    } else {
                        if (audio) {
                            stopAudio();
                        }
                    }
                });


    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // 半透明背景
        p.fillRect(rect(), QColor(0, 0, 0, 30));
        p.setPen(QPen(QColor(0, 255, 200), 2));

        if (buffer.isEmpty())
            return;

        int w = width();
        int h = height();
        float step = float(w) * 2 / buffer.size();

        QPainterPath path;
        path.moveTo(0, h / 2);

        for (int i = 0; i < buffer.size() / 2; ++i) {
            qint16 sample =
                *reinterpret_cast<const qint16 *>(buffer.constData() + i * 2);
            float y = (sample / c_smp) * (h / 2) + h / 2;
            path.lineTo(i * step, y);
        }

        //qDebug()<<this->geometry();
        p.drawPath(path);
    }

    // ---------- 拖拽 ----------
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) {
            dragging = true;
            dragPos = e->globalPosition().toPoint() - frameGeometry().topLeft();
        }
        QWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent *e) override {
        if (dragging) {
            //move(e->globalPosition().toPoint() - dragPos);
        }
        QWidget::mouseMoveEvent(e);
    }

    void mouseReleaseEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton)
            dragging = false;
        QWidget::mouseReleaseEvent(e);
    }
    // -------------------------


    QAudioDevice findTargetMic()
    {
        const auto devices = QMediaDevices::audioInputs();
        for (const QAudioDevice &d : devices) {
            if (d.description().contains("MIC-CM770", Qt::CaseInsensitive)) {
                return d;
            }
        }
        return QAudioDevice(); // invalid
    }
    void startAudio(const QAudioDevice &mic)
    {
        if (mic.isNull())
            return;

        if (audio) {
            audio->stop();
            audio->deleteLater();
            audio = nullptr;
            device = nullptr;
        }

        QAudioFormat format;
        format.setSampleRate(44100);
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::Int16);

        audio = new QAudioSource(mic, format, this);
        device = audio->start();

        qDebug() << "Audio started with:" << mic.description();
    }
    void stopAudio()
    {
        if (!audio)
            return;

        audio->stop();
        audio->deleteLater();
        audio = nullptr;
        device = nullptr;

        buffer.clear();

        qDebug() << "Audio stopped";
    }


private slots:
    void updateData() {
        if (!device)
            return;

        int bytes = audio->bytesAvailable();
        if (bytes <= 0)
            return;

        buffer.resize(bytes);
        device->read(buffer.data(), bytes);
        update();
    }

private:
    QAudioSource *audio = nullptr;
    QIODevice *device = nullptr;
    QByteArray buffer;

    bool dragging = false;
    QPoint dragPos;

    const float c_smp = 32768.0f / 4;
};

#include "main.moc"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 关键：隐藏窗口≠退出程序
    QApplication::setQuitOnLastWindowClosed(false);

    WaveWidget w;
    w.show();

    // -------- 系统托盘 --------
    QSystemTrayIcon tray;
    tray.setIcon(QIcon(":/icons.png")); // 建议放资源文件
    tray.setToolTip("Mic Waveform Wallpaper");

    QMenu menu;
    QAction showAction("显示");
    QAction hideAction("隐藏");
    QAction quitAction("退出");

    QObject::connect(&showAction, &QAction::triggered, &w, &QWidget::show);
    QObject::connect(&hideAction, &QAction::triggered, &w, &QWidget::hide);
    QObject::connect(&quitAction, &QAction::triggered, &app, &QApplication::quit);

    menu.addAction(&showAction);
    menu.addAction(&hideAction);
    menu.addSeparator();
    menu.addAction(&quitAction);

    tray.setContextMenu(&menu);
    tray.show();

    // 单击托盘切换显示
    QObject::connect(
        &tray, &QSystemTrayIcon::activated,
        [&w](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger) {
                w.isVisible() ? w.hide() : w.show();
            }
        });

    return app.exec();
}
