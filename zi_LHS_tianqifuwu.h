#pragma once

#include <QWidget>
#include "ui_zi_LHS_tianqifuwu.h"

class zi_LHS_tianqifuwu : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_tianqifuwu(QWidget* parent = nullptr);
    ~zi_LHS_tianqifuwu();

    // 新增：设置天气数据（供主界面调用）
    void setWeatherData(const QString& city, const QString& weatherInfo);
    void setWeatherTips(const QString& dressAdvice, const QString& rainTool, const QString& otherTips);

signals:
    // 新增：退出按钮触发的信号（通知主界面隐藏当前窗口）
    void fanhuiClicked();

private slots:
    // 新增：退出按钮槽函数
    void on_tuichu_clicked();

private:
    Ui::zi_LHS_tianqifuwuClass ui;
};