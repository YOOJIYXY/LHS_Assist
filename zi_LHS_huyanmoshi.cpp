#include "zi_LHS_huyanmoshi.h"
#include <QScreen>
#include <QGuiApplication>
#include <QMessageBox>
#include <QKeyEvent>
#include <QDebug>
#include <QCheckBox>
#include <QButtonGroup>
#include <QLabel>
#include <QVBoxLayout>

zi_LHS_huyanmoshi::zi_LHS_huyanmoshi(QWidget* parent)
    : QWidget(parent)
    , flashCount(0)
    , isFlashWarningActive(false)
    , sensitivityLevel(1)
    , brightnessWarningSuppressed(false)
    , lastScreenBrightness(-1)
    , lastCameraBrightness(-1)
    , overlayWidget(nullptr)
    , overlayLabel(nullptr)
{
    ui.setupUi(this);

    // 按钮组互斥
    QButtonGroup* baoGroup = new QButtonGroup(this);
    baoGroup->addButton(ui.baoopen);
    baoGroup->addButton(ui.baooff);
    baoGroup->setExclusive(true);

    QButtonGroup* huanGroup = new QButtonGroup(this);
    huanGroup->addButton(ui.huanon);
    huanGroup->addButton(ui.huanoff);
    huanGroup->setExclusive(true);

    // 屏幕检测定时器（100ms）
    timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer, &QTimer::timeout, this, &zi_LHS_huyanmoshi::onTimeout);

    // 摄像头定时器（10分钟 = 600000 ms）
    cameraTimer = new QTimer(this);
    cameraTimer->setInterval(600000);
    connect(cameraTimer, &QTimer::timeout, this, &zi_LHS_huyanmoshi::onCameraTimeout);

    // 滑块
    ui.baotiao->setRange(0, 2);
    ui.baotiao->setTickInterval(1);
    ui.baotiao->setTickPosition(QSlider::TicksBelow);
    connect(ui.baotiao, &QSlider::valueChanged, this, &zi_LHS_huyanmoshi::onBaoTiaoValueChanged);

    // 开关连接
    connect(ui.baoopen, &QRadioButton::toggled, this, &zi_LHS_huyanmoshi::onBaoOpenToggled);
    connect(ui.baooff, &QRadioButton::toggled, this, &zi_LHS_huyanmoshi::onBaoOpenToggled);
    connect(ui.huanon, &QRadioButton::toggled, this, &zi_LHS_huyanmoshi::onHuanOpenToggled);
    connect(ui.fanhui, &QPushButton::clicked, this, &zi_LHS_huyanmoshi::fanhuiClicked);

    // 初始状态
    ui.baooff->setChecked(true);
    ui.huanoff->setChecked(true);
    ui.label_7->setText("注：环境光检测每10分钟使用一次摄像头，不会持续占用。");
    ui.tishi->setText("待机");
}

zi_LHS_huyanmoshi::~zi_LHS_huyanmoshi()
{
    timer->stop();
    cameraTimer->stop();
    if (cap.isOpened()) cap.release();
    if (overlayWidget) delete overlayWidget;
}

void zi_LHS_huyanmoshi::onTimeout()
{
    cv::Mat current = grabScreen();
    if (current.empty()) return;

    // 更新屏幕亮度
    lastScreenBrightness = computeBrightness(current);

    // 防爆闪检测
    if (ui.baoopen->isChecked() && !isFlashWarningActive) {
        if (!lastScreen.empty()) {
            bool flashed = detectFlash(current);
            qDebug() << "[爆闪检测] 画面变化比例触发:" << flashed;

            if (flashed) {
                if (sensitivityLevel == 2) {
                    flashCount++;
                    qDebug() << "[爆闪检测] 高灵敏度计数:" << flashCount;
                    if (flashCount >= 3) {
                        showFlashWarning();
                        flashCount = 0;
                    }
                }
                else {
                    if (!flashTimer.isValid()) {
                        flashTimer.start();
                        qDebug() << "[爆闪检测] 中/低灵敏度计时器启动";
                    }
                    else {
                        qint64 elapsed = flashTimer.elapsed();
                        if ((sensitivityLevel == 0 && elapsed >= 3000) ||
                            (sensitivityLevel == 1 && elapsed >= 1000)) {
                            showFlashWarning();
                            flashTimer.invalidate();
                        }
                    }
                }
            }
            else {
                flashCount = 0;
                if (flashTimer.isValid()) {
                    qDebug() << "[爆闪检测] 无闪烁，重置计时器";
                    flashTimer.invalidate();
                }
            }
        }
        lastScreen = current.clone();
    }
}

cv::Mat zi_LHS_huyanmoshi::grabScreen()
{
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) return cv::Mat();
    QPixmap pixmap = screen->grabWindow(0);
    QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGB888);
    cv::Mat mat(image.height(), image.width(), CV_8UC3, const_cast<uchar*>(image.bits()), image.bytesPerLine());
    return mat.clone();
}

int zi_LHS_huyanmoshi::computeBrightness(const cv::Mat& img, bool isBGR)
{
    cv::Mat gray;
    if (isBGR)
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    else
        cv::cvtColor(img, gray, cv::COLOR_RGB2GRAY);
    cv::Scalar mean = cv::mean(gray);
    return static_cast<int>(mean[0]);
}

bool zi_LHS_huyanmoshi::detectFlash(const cv::Mat& current)
{
    if (lastScreen.empty()) return false;
    cv::Mat grayLast, grayCurrent;
    cv::cvtColor(lastScreen, grayLast, cv::COLOR_RGB2GRAY);
    cv::cvtColor(current, grayCurrent, cv::COLOR_RGB2GRAY);

    cv::Mat diff;
    cv::absdiff(grayLast, grayCurrent, diff);
    cv::threshold(diff, diff, 50, 255, cv::THRESH_BINARY);

    int changedPixels = cv::countNonZero(diff);
    int totalPixels = diff.rows * diff.cols;
    double ratio = static_cast<double>(changedPixels) / totalPixels;

    qDebug() << "[爆闪检测] 变化像素比例:" << ratio;
    return ratio > 0.1;
}

void zi_LHS_huyanmoshi::onBaoTiaoValueChanged(int value)
{
    int snapped = qBound(0, value, 2);
    if (value != snapped) ui.baotiao->setValue(snapped);
    sensitivityLevel = snapped;
    QString levelStr = (snapped == 0) ? "低" : (snapped == 1) ? "中" : "高";
    updateTip(QString("防爆闪灵敏度已设为【%1】").arg(levelStr));
    qDebug() << "[设置] 防爆闪灵敏度:" << levelStr;
}

void zi_LHS_huyanmoshi::onBaoOpenToggled(bool)
{
    bool isOpen = ui.baoopen->isChecked();
    if (isOpen) {
        timer->start();
        updateTip("防爆闪功能已开启");
        qDebug() << "[功能] 防爆闪已开启";
    }
    else {
        if (!ui.huanon->isChecked()) timer->stop();
        updateTip("防爆闪功能已关闭");
        qDebug() << "[功能] 防爆闪已关闭";
    }
}

void zi_LHS_huyanmoshi::onHuanOpenToggled(bool)
{
    bool isOpen = ui.huanon->isChecked();
    if (isOpen) {
        timer->start();
        cameraTimer->start();
        updateTip("环境亮度监测已开启（每10分钟检测一次）");
        brightnessWarningSuppressed = false;
        qDebug() << "[功能] 环境监测已开启，立即执行首次检测";
        performCameraCheck();  // 立即检测一次
    }
    else {
        cameraTimer->stop();
        if (!ui.baoopen->isChecked()) timer->stop();
        updateTip("环境亮度监测已关闭");
        if (cap.isOpened()) cap.release();
        qDebug() << "[功能] 环境监测已关闭";
    }
}

void zi_LHS_huyanmoshi::performCameraCheck()
{
    if (brightnessWarningSuppressed || ui.huanoff->isChecked()) return;
    qDebug() << "[环境监测] 开始摄像头检测...";

    if (!cap.isOpened()) {
        if (!cap.open(0)) {
            updateTip("无法打开摄像头，请检查设备");
            qDebug() << "[环境监测] 摄像头打开失败";
            return;
        }
    }

    cv::Mat frame;
    cap >> frame;
    if (frame.empty()) {
        updateTip("摄像头画面获取失败");
        cap.release();
        qDebug() << "[环境监测] 画面为空";
        return;
    }

    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    int camBrightness = static_cast<int>(cv::mean(gray)[0]);
    lastCameraBrightness = camBrightness;
    cap.release();
    qDebug() << "[环境监测] 环境亮度值:" << camBrightness << ", 屏幕亮度值:" << lastScreenBrightness;

    if (lastScreenBrightness < 0) return;

    double ratio = static_cast<double>(camBrightness) / lastScreenBrightness;
    QString message;
    if (ratio < 0.5) {
        message = "环境光线过暗，建议调低屏幕亮度或增加环境光。";
    }
    else if (ratio > 1.5) {
        message = "环境光线过亮，建议调高屏幕亮度或减少环境光。";
    }
    else {
        qDebug() << "[环境监测] 亮度比例正常:" << ratio;
        return;
    }

    showBrightnessWarning(message);
}

void zi_LHS_huyanmoshi::onCameraTimeout()
{
    performCameraCheck();
}

void zi_LHS_huyanmoshi::showFlashWarning()
{
    qDebug() << "[警告] 爆闪触发，暂停画面";
    isFlashWarningActive = true;
    pauseScreen(true);

    QMessageBox::warning(this, "防爆闪", "检测到爆闪，画面已暂停。\n按 ESC 键恢复。", QMessageBox::Ok);
    updateTip("爆闪触发，画面暂停");
}

void zi_LHS_huyanmoshi::showBrightnessWarning(const QString& message)
{
    if (brightnessWarningSuppressed) return;

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("环境亮度提醒");
    msgBox.setText(message);
    QCheckBox* cb = new QCheckBox("不再提示");
    msgBox.setCheckBox(cb);
    msgBox.addButton(QMessageBox::Ok);
    msgBox.exec();

    if (cb->isChecked()) {
        brightnessWarningSuppressed = true;
        updateTip("亮度提醒已关闭（不再打扰）");
        qDebug() << "[环境监测] 用户勾选“不再提示”";
    }
    else {
        updateTip("亮度提醒已发出");
    }
}

void zi_LHS_huyanmoshi::pauseScreen(bool pause)
{
    if (pause) {
        if (overlayWidget) return;
        overlayWidget = new QWidget(nullptr);
        overlayWidget->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        overlayWidget->setAttribute(Qt::WA_TranslucentBackground);
        overlayWidget->setStyleSheet("background-color: rgba(0, 0, 0, 150);");
        overlayWidget->showFullScreen();

        overlayLabel = new QLabel(overlayWidget);
        overlayLabel->setText("⏸ 爆闪暂停\n按 ESC 键恢复");
        overlayLabel->setStyleSheet("color: white; font-size: 32px; font-weight: bold;");
        overlayLabel->setAlignment(Qt::AlignCenter);
        QVBoxLayout* layout = new QVBoxLayout(overlayWidget);
        layout->addWidget(overlayLabel);
        overlayWidget->setLayout(layout);

        qDebug() << "[画面] 全屏遮罩已显示";
    }
    else {
        if (overlayWidget) {
            overlayWidget->close();
            delete overlayWidget;
            overlayWidget = nullptr;
            overlayLabel = nullptr;
            qDebug() << "[画面] 遮罩已关闭";
        }
    }
}

void zi_LHS_huyanmoshi::updateTip(const QString& text)
{
    ui.tishi->setText(text);
}

void zi_LHS_huyanmoshi::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && isFlashWarningActive) {
        isFlashWarningActive = false;
        pauseScreen(false);
        updateTip("已退出爆闪暂停");
        qDebug() << "[交互] ESC 键恢复画面";
    }
    QWidget::keyPressEvent(event);
}