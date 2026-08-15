#pragma once

#include <QWidget>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDate>
#include <QDir> // 新增：目录操作
#include "ui_zi_LHS_shenghuoanpai.h"
#include "DbHelper.h" // 新增：数据库辅助类

class zi_LHS_shenghuoanpai : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_shenghuoanpai(QWidget* parent = nullptr);
    ~zi_LHS_shenghuoanpai();
    // 新增：设置登录账号（用于生成TXT文件名）
    void setLoginAccount(const QString& account);

signals:
    void fanhuiClicked(); // 返回按钮点击信号
    void anpaiChanged(); // 新增：安排内容变更信号（用于通知主界面刷新）

private:
    Ui::zi_LHS_shenghuoanpaiClass ui;
    QString m_loginAccount; // 登录账号（TXT文件名）
    QString m_txtFilePath;  // TXT文件完整路径

    // 辅助方法
    bool validateAccount(const QString& account); // 新增：验证账号是否存在于数据库
    void initTxtFile(); // 初始化TXT文件（不存在则创建）
    void loadAllAnpai(); // 加载TXT中所有安排到suoyouanpai
    bool saveContentToTxt(const QString& content); // 保存内容到TXT

private slots:
    void on_fanhui_clicked(); // 返回按钮槽函数
    void on_tianjia_clicked(); // 添加安排槽函数
    void on_chaxun_clicked();  // 查询安排槽函数
    void on_surexiugai_clicked(); // 确认修改槽函数
    void on_noxiugai_clicked();   // 取消修改槽函数
};