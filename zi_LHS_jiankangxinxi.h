#pragma once

#include <QWidget>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDir>
#include <QCoreApplication>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include "ui_zi_LHS_jiankangxinxi.h"
#include "DbHelper.h"

class zi_LHS_jiankangxinxi : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_jiankangxinxi(QWidget* parent = nullptr);
    ~zi_LHS_jiankangxinxi();

    // 设置登录账号
    void setLoginAccount(const QString& account);

signals:
    void tuichuClicked(); // 返回按钮点击信号

private:
    Ui::zi_LHS_jiankangxinxiClass ui;
    QString m_loginAccount; // 登录账号
    QString m_txtFilePath;  // 健康信息文件路径

    // 辅助方法
    bool validateAccount(const QString& account); // 验证账号是否存在
    void initHealthFile(); // 初始化健康信息文件
    void loadHealthInfo(); // 加载健康信息到UI
    void saveHealthInfo(); // 保存健康信息到文件
    void clearAllFields(); // 清空所有输入字段
    void updateBingdejilu(); // 更新病史记录显示
    QString getCurrentDate(); // 获取当前日期
    bool isDangqianModified(); // 检查当前疾病是否被修改
    QString getOriginalDangqian(); // 获取原始的当前疾病

private:
    QJsonObject m_healthData; // 存储当前健康数据的JSON对象
    QString m_originalDangqian; // 原始当前疾病内容（用于判断是否修改）

private slots:
    void on_tuichu_clicked(); // 返回按钮槽函数
    void on_quxiaoxiugai_clicked(); // 取消修改按钮槽函数
    void on_shanchusuoyou_clicked(); // 清空按钮槽函数
    void on_querenxiugai_clicked(); // 确认修改按钮槽函数
    void on_chakan_clicked(); // 查看文件按钮槽函数

    // 监听当前疾病变化
    void on_dangqian_textChanged();
};