#pragma once

#include <QWidget>
#include <QNetworkAccessManager>
#include "ui_zi_LHS_jinjihujiu.h"

class zi_LHS_jinjihujiu : public QWidget
{
    Q_OBJECT

public:
    zi_LHS_jinjihujiu(QWidget* parent = nullptr);
    ~zi_LHS_jinjihujiu();

    void setLoginAccount(const QString& account); // 设置当前登录账号
    void sendEmergencySMS();                       // 发送紧急求助短信（公开方法）

signals:
    void fanhuiClicked();                          // 返回主界面信号
    void hotKeyChanged(const QString& shortcut);   // 快捷键变更信号

private slots:
    void on_fanhui_clicked();               // 返回按钮
    void on_jinji01_toggled(bool checked);  // 开启快捷键功能
    void on_jinji02_toggled(bool checked);  // 关闭快捷键功能
    void on_sandian_clicked();              // 三点按钮（显示/隐藏联系人面板）
    void on_dingwei_clicked();              // 定位按钮
    void on_queding_clicked();              // 确定（保存联系人信息）
    void on_quxiao_clicked();               // 取消（隐藏联系人面板）
    void on_xiugai_clicked();               // 修改快捷键按钮
    void on_querenanjian_clicked();         // 确认快捷键按钮
    void onNetReply(QNetworkReply* reply);  // 网络请求回调

private:
    Ui::zi_LHS_jinjihujiuClass ui;
    QString m_loginAccount;              // 当前登录账号
    QNetworkAccessManager* m_netMgr;     // 网络管理器
    bool m_editingShortcut;              // 是否正在编辑快捷键
    QStringList m_keySequences;          // 存储按键序列（最多3个）

    // 短信发送计数
    int m_smsPendingCount;               // 待发送的短信数量
    int m_smsSuccessCount;               // 成功发送的短信数量

    bool eventFilter(QObject* obj, QEvent* event) override;
    void loadShortcutFromFile();         // 从文件加载快捷键并显示
    void loadContactsFromFile();         // 从文件加载联系人信息到frame_2
    void saveAllToFile();                // 保存所有信息（快捷键+联系人+位置）到文件
    bool isHotKey(const QString& combo); // 判断是否为热门快捷键组合
    QString buildSmsContent();           // 构建短信内容（用于日志）
    QString getCurrentDateTime();        // 获取当前时间字符串
};