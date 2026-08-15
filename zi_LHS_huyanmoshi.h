#pragma once

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <opencv2/opencv.hpp>
#include "ui_zi_LHS_huyanmoshi.h"

class QLabel;

class zi_LHS_huyanmoshi : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_huyanmoshi(QWidget* parent = nullptr);
    ~zi_LHS_huyanmoshi();

signals:
    void fanhuiClicked();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onTimeout();
    void onBaoTiaoValueChanged(int);
    void onBaoOpenToggled(bool);
    void onHuanOpenToggled(bool);
    void onCameraTimeout();
    void showFlashWarning();
    void showBrightnessWarning(const QString& message);

private:
    Ui::zi_LHS_huyanmoshiClass ui;
    QTimer* timer;
    QTimer* cameraTimer;

    // 爆闪检测相关
    cv::Mat lastScreen;
    int flashCount;
    QElapsedTimer flashTimer;
    bool isFlashWarningActive;
    int sensitivityLevel;               // 0低 1中 2高

    // 亮度检测相关
    bool brightnessWarningSuppressed;
    int lastScreenBrightness;
    int lastCameraBrightness;
    cv::VideoCapture cap;

    // 画面暂停遮罩窗口
    QWidget* overlayWidget;
    QLabel* overlayLabel;

    // 辅助函数
    cv::Mat grabScreen();
    int computeBrightness(const cv::Mat& img, bool isBGR = false);
    bool detectFlash(const cv::Mat& current);
    void updateTip(const QString& text);
    void pauseScreen(bool pause);
    void performCameraCheck();          // 执行一次摄像头环境光检测
};