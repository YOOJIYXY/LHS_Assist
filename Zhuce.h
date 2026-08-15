#pragma once

#include <QMainWindow>
#include <qcolor.h>
#include "ui_Zhuce.h"
#include "LHS_Assist.h"//登录界面类
#include <QSqlQuery>
#include <QSqlDatabase>
#include <QSqlError>

// 提前声明登录界面类，避免循环包含
class LHS_Assist;

namespace Ui {
	class ZhuceClass;
}

class Zhuce : public QMainWindow
{
	Q_OBJECT

public:
	Zhuce(QWidget *parent = nullptr);
	~Zhuce();
signals:
	void back();

private slots:
    // 账号输入变化时验证
    void onZhangHaoTextChanged(const QString& text);
    // 密码输入变化时验证
    void onMimaTextChanged(const QString& text);
    // 确认密码输入变化时验证（含一致性校验）
    void onSureMimaTextChanged(const QString& text);
    // 确认注册按钮点击事件（汇总所有验证）
    void onPBsureAndDengluClicked();

private:
	Ui::ZhuceClass *ui;
    // 重置输入框样式（恢复默认）
    void resetLineEditStyle(QLineEdit* lineEdit);
    // 设置输入框错误样式（边框变红）
    void setLineEditErrorStyle(QLineEdit* lineEdit);
    // 验证账号合法性（纯数字+11位），返回是否合法
    bool validateZhangHao(const QString& text);
    // 验证密码合法性（6-16位），返回是否合法
    bool validateMima(const QString& text);
    // 验证密码与确认密码一致性，返回是否一致
    bool validateMimaMatch();
    // 初始化数据库连接
    bool initDatabaseConnection();
};

