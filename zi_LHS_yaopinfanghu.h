#pragma once

#include <QWidget>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDate>
#include <QDir>
#include <QStringList>
#include "ui_zi_LHS_yaopinfanghu.h"
#include "DbHelper.h"

class zi_LHS_yaopinfanghu : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_yaopinfanghu(QWidget* parent = nullptr);
    ~zi_LHS_yaopinfanghu();

    // 设置登录账号（用于生成TXT文件名）
    void setLoginAccount(const QString& account);

signals:
    // 返回按钮点击信号（通知主界面）
    void fanhuiClicked();

private:
    Ui::zi_LHS_yaopinfanghuClass ui;
    QString m_loginAccount;      // 登录账号
    QString m_txtFilePath;       // 药品文件完整路径（账号_Medicine.txt）

    // 辅助方法
    bool validateAccount(const QString& account);  // 验证账号是否存在于数据库
    void initTxtFile();                            // 初始化TXT文件（不存在则创建）
    void loadAllMedicine();                        // 加载所有药品到cangkuyaopin
    bool saveContentToTxt(const QString& content); // 保存内容到TXT
    QString generateMedicineLine(const QString& name, const QDate& buyDate, int shelfLife); // 生成药品行
    void classifyMedicine();                       // 分类显示药品（正常/即将过期/已过期）
    int calculateRemainingMonths(const QDate& buyDate, int shelfLife); // 计算剩余月数

private slots:
    void on_tuichu_clicked();    // 返回按钮槽函数
    void on_addyao_clicked();    // 添加药品按钮槽函数
    void on_shanchusuoyou_clicked(); // 删除所有过期药品槽函数
};