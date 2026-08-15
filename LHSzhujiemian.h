#pragma once
#include <QMainWindow>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QVariantMap>
#include "ui_LHSzhujiemian.h"
#include <QDir>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QCoreApplication>
#include <QTextStream>
#include "LHS_Assist.h"//登录界面头文件
#include "zi_LHS_xiuxitishi.h"//休息提示头文件
#include "zi_LHS_shenghuoanpai.h"//生活安排头文件
#include "zi_LHS_tianqifuwu.h"//天气服务头文件
#include "zi_LHS_yaopinfanghu.h"//药品防护头文件
#include "zi_LHS_lianxiren.h"//联系人窗口头文件
#include "zi_LHS_jiankangxinxi.h"//健康信息窗口头文件
#include "zi_LHS_shipinfanghu.h"//食品防护头文件
#include "zi_LHS_jibingchaxun.h"//疾病查询头文件
#include "zi_LHS_jinjihujiu.h"//紧急呼救头文件
#include "zi_LHS_huyanmoshi.h"//护眼模式头文件
//#include "zi_LHS_yiqingshouce.h"//疾病查询头文件
#include "gl_LHS_shujuguanli.h"//管理员文件

class LHSzhujiemian : public QMainWindow
{
    Q_OBJECT
public:
    LHSzhujiemian(QWidget* parent = nullptr);
    ~LHSzhujiemian();
    void setLoginAccount(const QString& account); // 接收登录账号

public slots:
    void onGlobalHotkeyTriggered(); // 处理全局热键触发
signals:
    void backToLogin(); //返回登录界面信号
    void fanhuiClicked(); //返回按钮点击信号
private:
    Ui::LHSzhujiemianClass ui;
    int m_totalSec; // 累计秒数
    QString m_loginAccount; // 登录账号缓存
    QString m_txtFilePath; //联系人文件完整路径
    QTimer* m_timer; // 计时器
    QNetworkAccessManager* m_netMgr; // 网络管理
    zi_LHS_xiuxitishi* m_xiuxitishi;
    zi_LHS_xiuxitishi* m_restWin = nullptr; // 休息提示窗口指针
    zi_LHS_shenghuoanpai* m_lifeWin = nullptr; // 生活安排窗口指针
    zi_LHS_tianqifuwu* m_weatherWin = nullptr; //天气服务窗口指针
    zi_LHS_yaopinfanghu* m_medicineWin = nullptr;// 药品防护窗口指针
    zi_LHS_lianxiren* m_contactWin = nullptr; //联系人窗口指针
    zi_LHS_jiankangxinxi* m_healthWin = nullptr;//健康信息窗口指针
    zi_LHS_shipinfanghu* m_shipinWin = nullptr;//食品防护窗口指针
    zi_LHS_jibingchaxun* m_diseaseWin = nullptr;//疾病查询窗口指针
    zi_LHS_jinjihujiu* m_jinjiWin = nullptr;//紧急呼救窗口指针
    zi_LHS_huyanmoshi* m_huyan = nullptr;//护眼模式敞口指针
    gl_LHS_shujuguanli* m_adminWin = nullptr;  // 管理员窗口指针
    //zi_LHS_yiqingshouce* m_manualWin = nullptr; // 疫情防控手册窗口指针
    QString m_dressAdvice;  // 穿衣建议缓存
    QString m_rainTool;     // 雨具提示缓存
    QString m_otherTips;    // 其他注意缓存

    void resetLineEditStyle(QLineEdit* le);
    void setLineEditErrorStyle(QLineEdit* le);
    bool validateMima(const QString& pwd); // 复用注册页密码校验规则
    QString getAnpaiTxtPath(); // 获取当前账号的TXT文件路径
    QString getTodayEventsFromTxt(); // 从TXT读取当天的事件
    void refreshTodayEvents(); // 刷新shijianxiang显示当天事件
    QString parseWeatherInfo(const QJsonObject& weatherObj); //解析天气数据为指定格式
    void generateWeatherTips(const QJsonObject& weatherObj, QString& dressAdvice, QString& rainTool, QString& otherTips);

private slots:
    void updateTimer(); // 计时器更新
    void checkNetwork(); // 检查联网状态
    void onNetReply(QNetworkReply* reply); // 网络请求回调
    // 按钮槽函数
    void on_xiugaimima_clicked();
    void on_xiugaixinxi_clicked();
    void on_xinxiquxiao_clicked();
    void on_xinxiqueren_clicked();
    void on_mimaquxiao_clicked();
    void on_mimaqueren_clicked();
    void on_dingwei_clicked();
    void on_tuichu_clicked();
    void on_xiuxitishi_triggered();
    void on_shenghuoanpai_triggered();
    void on_tianqifuwu_triggered();
    void on_yaopinfanghu_triggered();
    void on_lianxiren_triggered();
    void on_jiankangxinxi_triggered();
    void on_shipinfanghu_triggered();
    void on_jibingchaxun_triggered();
    void on_quanguo_triggered();
    void on_shouce_triggered();
    void on_jinjihujiu_triggered();
    void on_huyanmoshi_triggered();
    void on_lastpb_clicked();          // 管理员登录按钮
    void onAdminWindowClosed();        // 管理员窗口关闭时处理

};