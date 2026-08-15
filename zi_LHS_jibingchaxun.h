#pragma once

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include "ui_zi_LHS_jibingchaxun.h"

class zi_LHS_jibingchaxun : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_jibingchaxun(QWidget* parent = nullptr);
    ~zi_LHS_jibingchaxun();

signals:
    void fanhuiClicked(); // 返回按钮信号

private slots:
    void on_chaxun_clicked();    // 查询按钮点击
    void on_tuichu_clicked();    // 返回按钮点击
    void onNetReply(QNetworkReply* reply); // 网络请求回调

private:
    Ui::zi_LHS_jibingchaxunClass ui;
    QNetworkAccessManager* m_netMgr; // 网络管理器
    QString parseJsonResponse(const QByteArray& data); // 解析JSON响应
};