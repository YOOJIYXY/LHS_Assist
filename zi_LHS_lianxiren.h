#pragma once

#include <QWidget>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDir>
#include <QCoreApplication>
#include "ui_zi_LHS_lianxiren.h"
#include "DbHelper.h"  // 包含数据库辅助类

class zi_LHS_lianxiren : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_lianxiren(QWidget* parent = nullptr);
    ~zi_LHS_lianxiren();

    // 设置登录账号
    void setLoginAccount(const QString& account);

signals:
    void tuichuClicked(); // 返回按钮点击信号

private:
    Ui::zi_LHS_lianxirenClass ui;
    QString m_loginAccount; // 登录账号
    QString m_txtFilePath;  // 联系人文件完整路径

    // 辅助方法
    bool validateAccount(const QString& account); // 验证账号是否存在于数据库
    void initContactFile(); // 初始化联系人文件
    void loadAllContacts(); // 加载所有联系人到电话簿
    bool saveContactsToFile(const QString& content); // 保存联系人到文件
    void addContactToFile(const QString& contactInfo); // 添加联系人到文件
    void deleteContactFromFile(const QString& contactToDelete); // 从文件中删除单个联系人
    void deleteSelectedContacts(); // 删除选中的多个联系人

private slots:
    void on_tuichu_clicked(); // 退出按钮槽函数
    void on_addren_clicked(); // 添加联系人按钮槽函数
    void on_chaxun_clicked(); // 查询按钮槽函数
    void on_shanchu_clicked(); // 删除按钮槽函数
};