#pragma once

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "ui_zi_LHS_shipinfanghu.h"
#include "zi_LHS_jiankangxinxi.h"

class zi_LHS_shipinfanghu : public QWidget
{
	Q_OBJECT

public:
	zi_LHS_shipinfanghu(QWidget* parent = nullptr);
	~zi_LHS_shipinfanghu();

	// 设置健康信息窗口指针，用于获取健康信息
	void setHealthInfoWindow(zi_LHS_jiankangxinxi* healthWindow);

	// 设置登录账号
	void setLoginAccount(const QString& account);

signals:
	void fanhuiClicked(); // 返回按钮点击信号

private:
	Ui::zi_LHS_shipinfanghuClass ui;
	QString m_loginAccount;
	QString m_txtFilePath; // 健康信息文件路径
	zi_LHS_jiankangxinxi* m_healthWindow; // 健康信息窗口指针
	QNetworkAccessManager* m_netMgr; // 网络管理器

	// 私有方法
	void loadHealthInfo(); // 加载健康信息
	QString getDangqianFromHealthFile(); // 从健康信息文件获取当前疾病
	QString getGuominfoodFromHealthFile(); // 从健康信息文件获取过敏食品

private slots:
	void on_tuichu_clicked(); // 返回按钮
	void on_cha_clicked(); // 查询按钮
	void onNetReply(QNetworkReply* reply); // 网络请求回调
};