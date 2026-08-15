#pragma once

#include <QWidget>
#include "ui_gl_LHS_shujuguanli.h"

class gl_LHS_shujuguanli : public QWidget
{
    Q_OBJECT

public:
    gl_LHS_shujuguanli(QWidget* parent = nullptr);
    ~gl_LHS_shujuguanli();
    void setLoginAccount(const QString& account);  // 接收登录账号

signals:
    void backToLogin();  // 返回登录界面信号

private slots:
    void on_mimachongzhi_clicked();
    void on_shujugeshi_clicked();
    void on_shujubeifen_clicked();
    void on_yichangxiuzheng_clicked();
    void on_yichangopen_clicked();
    void on_zhenglishuchu_clicked();
    void on_biubiu_clicked();
    void on_chongdeng_clicked();

private:
    Ui::gl_LHS_shujuguanliClass ui;
    QString m_loginAccount;

    //提前声明
    QString getAnpaiFilePath();
    QString getJiankangFilePath();
    QString getLianxirenFilePath();
    QString getMedicineFilePath();
    QString getQiuzhuFilePath();


    // 辅助函数
    //QString getAccountFilePath(const QString& folder, const QString& ext = ".txt");
    QStringList getAllAccountFiles();  // 获取该账号所有相关文件的完整路径
    void clearFileContent(const QString& filePath);
    QString readFileContent(const QString& filePath);
    bool writeFileContent(const QString& filePath, const QString& content);
    QString getDesktopPath();
};