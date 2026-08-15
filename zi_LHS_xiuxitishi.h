#pragma once
#include <QWidget>
#include <QTimer>
#include <QTime>
#include <QList>
#include "ui_zi_LHS_xiuxitishi.h"

// 时间任务结构体（统一存储各类安排）
struct TimeTask {
    QString taskName; // 任务名称
    QTime taskTime;   // 任务时间
};

namespace Ui {
    class zi_LHS_xiuxitishiClass; // 修正：UI类名与.ui文件一致
}

class zi_LHS_xiuxitishi : public QWidget
{
    Q_OBJECT
public:
    zi_LHS_xiuxitishi(QWidget* parent = nullptr);
    ~zi_LHS_xiuxitishi();

signals:
    void backToMain(); // 返回主界面信号
    void fanhuiClicked(); // 新增返回按钮点击信号
    void sendCountdownInfo(QString info); // 传递倒计时信息的信号
    void sendTipSignal(QString tip); // 传递提示信息的信号
private slots:
    // 选择组1（定时/预设）
    void on_dingshi_clicked();
    void on_yushe_clicked();
    // 选择组2（无需提示/弹幕提示）
    void on_wuxutishi_clicked();
    void on_tanchuangtishi_clicked();
    // 预设提示子按钮（健康/生病/自定义）
    void on_jiankang1_clicked();
    void on_shengbing2_clicked();
    void on_zidingyi3_clicked();
    // 定时提示按钮
    void on_dsquxiao_clicked();
    void on_dsqueding_clicked();
    // 健康模式按钮
    void on_jkqx_clicked();
    void on_jkqr_clicked();
    // 生病模式按钮
    void on_sbqx_clicked();
    void on_sbqr_clicked();
    // 自定义预设按钮
    void on_zjyqx_clicked();
    void on_zdyqr_clicked();
    // 计时控制按钮
    void on_tingzhi_clicked();
    void on_kaishi_clicked();
    void on_chongxin_clicked();
    // 倒计时更新
    void updateCountdown();
    // 检查当前任务
    void checkCurrentTask();
    // 返回按钮槽函数
    void on_fanhui_clicked();
private:
    Ui::zi_LHS_xiuxitishiClass* ui; // 修正：UI指针名与.ui文件一致
    QTimer* m_countdownTimer;  // 倒计时计时器
    QTimer* m_taskCheckTimer;  // 任务检查计时器
    int m_currentGzSec;        // 当前工作秒数
    int m_currentXxSec;        // 当前休息秒数
    int m_currentZdy1Sec;      // 自定义1秒数
    int m_currentZdy2Sec;      // 自定义2秒数
    int m_taskIndex;           // 任务指针（0-工作，1-休息，2-自定义1，3-自定义2）
    bool m_isPaused;           // 是否暂停
    QList<TimeTask> m_taskList; // 预设任务列表
    QList<TimeTask> m_xxLists[7]; // xx01-xx07存储容器

    // 初始化UI状态
    void initUiState();
    // 重置所有计时
    void resetAllCountdown();
    // 隐藏所有子界面
    void hideAllSubFrames();
    // 向xx容器添加任务
    void addToXXList(int xxIndex, const QString& taskName, const QTime& taskTime);
    // 刷新预设安排界面（修正：QFrame无setText，用QLabel显示）
    void refreshYusheAnpai();
    // 发送提示到主界面
    void sendTipToMain(const QString& tip);
};