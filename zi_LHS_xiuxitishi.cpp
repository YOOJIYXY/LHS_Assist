#include "zi_LHS_xiuxitishi.h"
#include "ui_zi_LHS_xiuxitishi.h"
#include <QMessageBox>
#include <QMetaObject>

// 构造函数：初始化UI、计时器和状态
zi_LHS_xiuxitishi::zi_LHS_xiuxitishi(QWidget* parent)
    : QWidget(parent),
    m_isPaused(false),
    m_taskIndex(0),
    m_currentGzSec(0),
    m_currentXxSec(0),
    m_currentZdy1Sec(0),
    m_currentZdy2Sec(0), 
    ui(new Ui::zi_LHS_xiuxitishiClass)
{
    ui->setupUi(this);
    initUiState(); // 初始化UI默认状态

    // 初始化计时器（1秒触发一次）
    m_countdownTimer = new QTimer(this);
    m_taskCheckTimer = new QTimer(this);
    m_countdownTimer->setInterval(1000);
    m_taskCheckTimer->setInterval(1000);

    // 绑定计时器信号槽
    connect(m_countdownTimer, &QTimer::timeout, this, &zi_LHS_xiuxitishi::updateCountdown);
    connect(m_taskCheckTimer, &QTimer::timeout, this, &zi_LHS_xiuxitishi::checkCurrentTask);

    // 启动任务检查计时器（实时监控预设任务）
    m_taskCheckTimer->start();
}

// 初始化UI状态：默认选择定时、隐藏子界面、禁用控件
void zi_LHS_xiuxitishi::initUiState()
{
    // 选择组1默认选中「定时」
    ui->dingshi->setChecked(true);
    ui->yushe->setChecked(false);

    // 选择组2默认选中「无需提示」
    ui->wuxutishi->setChecked(true);
    ui->tanchuangtishi->setChecked(false);

    // 隐藏所有子界面（只显示定时界面）
    hideAllSubFrames();
    ui->dingshitishi->show();

    // 隐藏倒计时显示和预设安排界面
    ui->daojishi->hide();
    ui->yusheanpai->hide();

    // 禁用重新计时按钮（默认未停止）
    ui->chongxin->setEnabled(false);

    // 初始化xx01-xx07容器为空
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }
    m_taskList.clear(); // 清空预设任务列表
}

// 隐藏所有子界面（统一控制界面切换）
void zi_LHS_xiuxitishi::hideAllSubFrames()
{
    ui->dingshitishi->hide();
    ui->yushetishi->hide();
    ui->jiangkangyushe->hide();
    ui->shengbingyushe->hide();
    ui->zidingyiyushe->hide();
    ui->daojishi->hide();
    ui->yusheanpai->hide();
}

// 选择组1：点击「定时」- 显示定时界面，隐藏其他
void zi_LHS_xiuxitishi::on_dingshi_clicked()
{
    if (ui->dingshi->isChecked()) {
        ui->yushe->setChecked(false);
        hideAllSubFrames();
        ui->dingshitishi->show();
    }
}

// 选择组1：点击「预设」- 显示预设主界面，隐藏其他
void zi_LHS_xiuxitishi::on_yushe_clicked()
{
    if (ui->yushe->isChecked()) {
        ui->dingshi->setChecked(false);
        hideAllSubFrames();
        ui->yushetishi->show();
    }
}

// 选择组2：点击「无需提示」- 仅切换状态，无额外操作
void zi_LHS_xiuxitishi::on_wuxutishi_clicked()
{
    if (ui->wuxutishi->isChecked()) {
        ui->tanchuangtishi->setChecked(false);
    }
}

// 选择组2：点击「弹幕提示」- 仅切换状态，触发时弹窗
void zi_LHS_xiuxitishi::on_tanchuangtishi_clicked()
{
    if (ui->tanchuangtishi->isChecked()) {
        ui->wuxutishi->setChecked(false);
    }
}

// 预设主界面：点击「健康模式」- 显示健康预设子界面
void zi_LHS_xiuxitishi::on_jiankang1_clicked()
{
    hideAllSubFrames();
    ui->dingshitishi->hide();
    ui->jiangkangyushe->show();
    ui->yushetishi->show(); // 保留预设主界面显示
    // 初始化健康模式默认时间（QTimeEdit支持setTime）
    ui->jkks->setTime(QTime::fromString("09:00", "HH:mm"));  // 开始时间：09:00
    ui->jkjs->setTime(QTime::fromString("21:00", "HH:mm"));  // 结束时间：21:00
    ui->jkwj->setTime(QTime::fromString("13:30", "HH:mm"));  // 眺望远处：13:30
    ui->jkkf->setTime(QTime::fromString("16:30", "HH:mm"));  // 咖啡时间：16:30
}

// 预设主界面：点击「生病模式」- 显示生病预设子界面
void zi_LHS_xiuxitishi::on_shengbing2_clicked()
{
    hideAllSubFrames();
    ui->shengbingyushe->show();
    ui->yushetishi->show();
    // 初始化生病模式默认时间（QTimeEdit支持setTime）
    ui->sbks->setTime(QTime::fromString("09:00", "HH:mm"));  // 开始时间：09:00
    ui->sbjs->setTime(QTime::fromString("23:00", "HH:mm"));  // 结束时间：23:00
}

// 预设主界面：点击「自定义模式」- 显示自定义预设子界面
void zi_LHS_xiuxitishi::on_zidingyi3_clicked()
{
    hideAllSubFrames();
    ui->zidingyiyushe->show();
    ui->yushetishi->show();
    // 清空自定义任务名称输入框
    ui->zdyshijian0->clear();
    ui->zdyshijian1->clear();
    ui->zdyshijian2->clear();
    ui->zdyshijian3->clear();
    ui->zdyshijian4->clear();
    ui->zdyshijian5->clear();
    ui->zdyshijian6->clear();

    // 初始化自定义时间选择器（QTimeEdit支持setTime）
    ui->zjytime0->setTime(QTime::currentTime());
    ui->zjytime1->setTime(QTime::currentTime());
    ui->zjytime2->setTime(QTime::currentTime());
    ui->zjytime3->setTime(QTime::currentTime());
    ui->zjytime4->setTime(QTime::currentTime());
    ui->zjytime5->setTime(QTime::currentTime());
    ui->zjytime6->setTime(QTime::currentTime());
}

// 定时界面：点击「取消」- 重置计时，隐藏定时界面
void zi_LHS_xiuxitishi::on_dsquxiao_clicked()
{
    resetAllCountdown(); // 重置所有计时状态
    hideAllSubFrames();
    ui->dingshi->setChecked(true); // 恢复默认选中定时
}

// 定时界面：点击「确认」- 初始化倒计时，显示倒计时界面
void zi_LHS_xiuxitishi::on_dsqueding_clicked()
{
    // 获取输入的倒计时（分钟转秒，便于计算）
    m_currentGzSec = ui->gongzuodjs->value() * 60;    // 工作时间（秒）
    m_currentXxSec = ui->xiuxidjs->value() * 60;      // 休息时间（秒）
    m_currentZdy1Sec = ui->zidingyidjs1->value() * 60;// 自定义1（秒）
    m_currentZdy2Sec = ui->zidingyidjs2->value() * 60;// 自定义2（秒）

    // 校验：至少设置一个倒计时时间
    if (m_currentGzSec <= 0 && m_currentXxSec <= 0 && m_currentZdy1Sec <= 0 && m_currentZdy2Sec <= 0) {
        QMessageBox::warning(this, "警告", "至少设置一个倒计时时间！");
        return;
    }

    // 初始化倒计时显示文本
    ui->gzdjs->setText(QString("工作时间：%1分%2秒").arg(m_currentGzSec / 60).arg(m_currentGzSec % 60));
    ui->xxdjs->setText(QString("休息时间：%1分%2秒").arg(m_currentXxSec / 60).arg(m_currentXxSec % 60));
    ui->zidingyi1djs->setText(QString("%1：%2分%3秒").arg(ui->zdytxt1->text().trimmed()).arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60));
    ui->zidingyi2djs->setText(QString("%1：%2分%3秒").arg(ui->zdytxt2->text().trimmed()).arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60));

    // 显示倒计时界面，开始计时（从工作时间开始）
    ui->daojishi->show();
    ui->dingshitishi->hide();
    ui->yushetishi->hide();
    m_taskIndex = 0; // 任务指针：0=工作，1=休息，2=自定义1，3=自定义2
    m_countdownTimer->start();
    m_isPaused = false;
    ui->chongxin->setEnabled(false); // 禁用重新计时
}

// 健康模式：点击「取消」- 清空任务，返回预设主界面
void zi_LHS_xiuxitishi::on_jkqx_clicked()
{
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }
    hideAllSubFrames();
    ui->yushetishi->show();
}

// 健康模式：点击「确认」- 生成任务列表，显示预设安排
void zi_LHS_xiuxitishi::on_jkqr_clicked()
{
    // 获取健康模式时间（QTimeEdit支持time()）
    QTime start = ui->jkks->time();
    QTime end = ui->jkjs->time();

    // 校验：开始时间不能晚于结束时间
    if (start > end) {
        QMessageBox::warning(this, "警告", "开始时间不能晚于结束时间！");
        return;
    }

    // 清空历史任务
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }

    // 生成健康模式任务（依次延后40分钟，固定节点除外）
    QTime task1 = start.addSecs(40 * 60);  // 起身接水（开始后40分钟）
    QTime task2 = start.addSecs(80 * 60);  // 中午睡觉（开始后80分钟）
    QTime task3 = start.addSecs(120 * 60); // 活动腰颈（开始后120分钟）
    QTime task4 = ui->jkwj->time();        // 眺望远处（固定13:30）
    QTime task5 = ui->jkkf->time();        // 咖啡时间（固定16:30）

    // 添加任务到列表（同时存入xx01-xx07容器）
    addToXXList(0, ui->jktxt0->text().trimmed(), start);    // xx01：开始时间
    addToXXList(1, ui->jktxt1->text().trimmed(), task1);    // xx02：起身接水
    addToXXList(2, ui->jktxt2->text().trimmed(), task2);    // xx03：中午睡觉
    addToXXList(3, ui->jktxt3->text().trimmed(), task3);    // xx04：活动腰颈
    addToXXList(4, ui->jktxt4->text().trimmed(), task4);    // xx05：眺望远处
    addToXXList(5, ui->jktxt5->text().trimmed(), task5);    // xx06：咖啡时间
    addToXXList(6, ui->jktxt6->text().trimmed(), end);      // xx07：结束时间

    // 刷新预设安排界面
    refreshYusheAnpai();
    hideAllSubFrames();
    ui->yusheanpai->show();
}

// 生病模式：点击「取消」- 清空任务，返回预设主界面
void zi_LHS_xiuxitishi::on_sbqx_clicked()
{
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }
    hideAllSubFrames();
    ui->yushetishi->show();
}

// 生病模式：点击「确认」- 生成任务列表，显示预设安排
void zi_LHS_xiuxitishi::on_sbqr_clicked()
{
    // 获取生病模式时间（QTimeEdit支持time()）
    QTime start = ui->sbks->time();
    QTime end = ui->sbjs->time();

    // 校验：开始时间不能晚于结束时间
    if (start > end) {
        QMessageBox::warning(this, "警告", "开始时间不能晚于结束时间！");
        return;
    }

    // 清空历史任务
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }

    // 生成生病模式任务（依次延后8小时/40分钟）
    QTime task1 = start.addSecs(20 * 60);  // 早上吃药（开始后20分钟）
    QTime task2 = start.addSecs(40 * 60);   // 轻微活动（开始后40分钟）
    QTime task3 = start.addSecs(4 * 3600); // 中午吃药（开始后8小时）
    QTime task4 = start.addSecs(20 * 3600); // 晚上睡觉（开始后12小时）
    QTime task5 = start.addSecs(12 * 3600); // 晚上吃药（开始后16小时）

    // 添加任务到列表（同时存入xx01-xx07容器）
    addToXXList(0, ui->sbtxt0->text().trimmed(), start);    // xx01：开始时间
    addToXXList(1, ui->sbtxt1->text().trimmed(), task1);    // xx02：早上吃药
    addToXXList(2, ui->sbtxt2->text().trimmed(), task2);    // xx03：轻微活动
    addToXXList(3, ui->sbtxt3->text().trimmed(), task3);    // xx04：中午吃药
    addToXXList(4, ui->sbtxt4->text().trimmed(), task4);    // xx05：晚上睡觉
    addToXXList(5, ui->sbtxt5->text().trimmed(), task5);    // xx06：晚上吃药
    addToXXList(6, ui->sbtxt6->text().trimmed(), end);      // xx07：结束时间

    // 刷新预设安排界面
    refreshYusheAnpai();
    hideAllSubFrames();
    ui->yusheanpai->show();
}

// 自定义预设：点击「取消」- 清空输入，返回预设主界面
void zi_LHS_xiuxitishi::on_zjyqx_clicked()
{
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }
    hideAllSubFrames();
    ui->yushetishi->show();
}

// 自定义预设：点击「确认」- 生成任务列表，显示预设安排
void zi_LHS_xiuxitishi::on_zdyqr_clicked()
{
    // 清空历史任务
    m_taskList.clear();
    for (int i = 0; i < 7; i++) {
        m_xxLists[i].clear();
    }

    // 读取自定义任务（非空才添加，QTimeEdit支持time()）
    if (!ui->zdyshijian0->text().trimmed().isEmpty()) {
        addToXXList(0, ui->zdyshijian0->text().trimmed(), ui->zjytime0->time());
    }
    if (!ui->zdyshijian1->text().trimmed().isEmpty()) {
        addToXXList(1, ui->zdyshijian1->text().trimmed(), ui->zjytime1->time());
    }
    if (!ui->zdyshijian2->text().trimmed().isEmpty()) {
        addToXXList(2, ui->zdyshijian2->text().trimmed(), ui->zjytime2->time());
    }
    if (!ui->zdyshijian3->text().trimmed().isEmpty()) {
        addToXXList(3, ui->zdyshijian3->text().trimmed(), ui->zjytime3->time());
    }
    if (!ui->zdyshijian4->text().trimmed().isEmpty()) {
        addToXXList(4, ui->zdyshijian4->text().trimmed(), ui->zjytime4->time());
    }
    if (!ui->zdyshijian5->text().trimmed().isEmpty()) {
        addToXXList(5, ui->zdyshijian5->text().trimmed(), ui->zjytime5->time());
    }
    if (!ui->zdyshijian6->text().trimmed().isEmpty()) {
        addToXXList(6, ui->zdyshijian6->text().trimmed(), ui->zjytime6->time());
    }

    // 刷新预设安排界面
    refreshYusheAnpai();
    hideAllSubFrames();
    ui->yusheanpai->show();
}

// 计时控制：点击「停止计时」- 暂停倒计时，启用重新计时
void zi_LHS_xiuxitishi::on_tingzhi_clicked()
{
    if (!m_isPaused) {
        m_countdownTimer->stop();
        m_isPaused = true;
        ui->chongxin->setEnabled(true); // 启用重新计时
    }
}

// 计时控制：点击「开始计时」- 恢复倒计时
void zi_LHS_xiuxitishi::on_kaishi_clicked()
{
    if (m_isPaused) {
        m_countdownTimer->start();
        m_isPaused = false;
        ui->chongxin->setEnabled(false); // 禁用重新计时
    }
}

// 计时控制：点击「重新计时」- 重置所有计时，重新开始
void zi_LHS_xiuxitishi::on_chongxin_clicked()
{
    resetAllCountdown();
    on_dsqueding_clicked(); // 重新触发确认逻辑（复用初始化代码）
}

// 重置所有计时状态（时间、指针、控件）
void zi_LHS_xiuxitishi::resetAllCountdown()
{
    // 停止计时器
    if (m_countdownTimer->isActive()) {
        m_countdownTimer->stop();
    }

    // 重置计时变量
    m_currentGzSec = 0;
    m_currentXxSec = 0;
    m_currentZdy1Sec = 0;
    m_currentZdy2Sec = 0;
    m_taskIndex = 0;
    m_isPaused = false;

    // 清空倒计时显示
    ui->gzdjs->setText("工作时间：0分0秒");
    ui->xxdjs->setText("休息时间：0分0秒");
    ui->zidingyi1djs->setText("自定义1：0分0秒");
    ui->zidingyi2djs->setText("自定义2：0分0秒");

    // 禁用重新计时按钮
    ui->chongxin->setEnabled(false);
}

// 更新倒计时：按任务指针顺序切换，触发提示
void zi_LHS_xiuxitishi::updateCountdown()
{
    QString countdownInfo; // 实时倒计时拼接文本
    switch (m_taskIndex) {
    case 0: // 工作时间倒计时
        if (m_currentGzSec <= 0) {
            sendTipToMain("工作时间结束，开始休息！");
            m_taskIndex = 1;
            break;
        }
        m_currentGzSec--;
        ui->gzdjs->setText(QString("工作时间：%1分%2秒").arg(m_currentGzSec / 60).arg(m_currentGzSec % 60));
        // 拼接实时倒计时信息
        countdownInfo = QString("工作时间：%1分%2秒 | 休息时间：%3分%4秒 | 自定义1：%5分%6秒 | 自定义2：%7分%8秒")
            .arg(m_currentGzSec / 60).arg(m_currentGzSec % 60)
            .arg(m_currentXxSec / 60).arg(m_currentXxSec % 60)
            .arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60)
            .arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60);
        emit sendCountdownInfo(countdownInfo); // 发送倒计时信号
        break;

    case 1: // 休息时间倒计时
        if (m_currentXxSec <= 0) {
            sendTipToMain("休息时间结束，开始自定义1任务！");
            m_taskIndex = 2;
            break;
        }
        m_currentXxSec--;
        ui->xxdjs->setText(QString("休息时间：%1分%2秒").arg(m_currentXxSec / 60).arg(m_currentXxSec % 60));
        // 拼接实时倒计时信息
        countdownInfo = QString("工作时间：%1分%2秒 | 休息时间：%3分%4秒 | 自定义1：%5分%6秒 | 自定义2：%7分%8秒")
            .arg(m_currentGzSec / 60).arg(m_currentGzSec % 60)
            .arg(m_currentXxSec / 60).arg(m_currentXxSec % 60)
            .arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60)
            .arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60);
        emit sendCountdownInfo(countdownInfo); // 发送倒计时信号
        break;

    case 2: // 自定义1倒计时
        if (m_currentZdy1Sec <= 0) {
            QString tip = QString("%1结束，开始自定义2任务！").arg(ui->zdytxt1->text().trimmed().isEmpty() ? "自定义1" : ui->zdytxt1->text().trimmed());
            sendTipToMain(tip);
            m_taskIndex = 3;
            break;
        }
        m_currentZdy1Sec--;
        ui->zidingyi1djs->setText(QString("%1：%2分%3秒").arg(ui->zdytxt1->text().trimmed().isEmpty() ? "自定义1" : ui->zdytxt1->text().trimmed()).arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60));
        // 拼接实时倒计时信息
        countdownInfo = QString("工作时间：%1分%2秒 | 休息时间：%3分%4秒 | 自定义1：%5分%6秒 | 自定义2：%7分%8秒")
            .arg(m_currentGzSec / 60).arg(m_currentGzSec % 60)
            .arg(m_currentXxSec / 60).arg(m_currentXxSec % 60)
            .arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60)
            .arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60);
        emit sendCountdownInfo(countdownInfo); // 发送倒计时信号
        break;

    case 3: // 自定义2倒计时
        if (m_currentZdy2Sec <= 0) {
            QString tip = QString("%1结束，所有计时完成！").arg(ui->zdytxt2->text().trimmed().isEmpty() ? "自定义2" : ui->zdytxt2->text().trimmed());
            sendTipToMain(tip);
            m_countdownTimer->stop();
            ui->chongxin->setEnabled(true);
            break;
        }
        m_currentZdy2Sec--;
        ui->zidingyi2djs->setText(QString("%1：%2分%3秒").arg(ui->zdytxt2->text().trimmed().isEmpty() ? "自定义2" : ui->zdytxt2->text().trimmed()).arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60));
        // 拼接实时倒计时信息
        countdownInfo = QString("工作时间：%1分%2秒 | 休息时间：%3分%4秒 | 自定义1：%5分%6秒 | 自定义2：%7分%8秒")
            .arg(m_currentGzSec / 60).arg(m_currentGzSec % 60)
            .arg(m_currentXxSec / 60).arg(m_currentXxSec % 60)
            .arg(m_currentZdy1Sec / 60).arg(m_currentZdy1Sec % 60)
            .arg(m_currentZdy2Sec / 60).arg(m_currentZdy2Sec % 60);
        emit sendCountdownInfo(countdownInfo); // 发送倒计时信号
        break;

    default:
        m_countdownTimer->stop();
        break;
    }
}

// 检查当前预设任务：时间匹配时触发提示
void zi_LHS_xiuxitishi::checkCurrentTask()
{
    QTime currentTime = QTime::currentTime(); // 当前系统时间

    // 遍历所有预设任务，检查是否到时间
    for (const auto& task : m_taskList) {
        // 精确到分钟（忽略秒数）
        if (currentTime.hour() == task.taskTime.hour() && currentTime.minute() == task.taskTime.minute()) {
            QString tip = QString("预设任务提醒：%1").arg(task.taskName);
            sendTipToMain(tip);
        }
    }
}

// 发送提示到主界面：通过信号传递，更新主界面tixingxiang
void zi_LHS_xiuxitishi::sendTipToMain(const QString& tip)
{
    // 1. 发送提示信号给主界面
    emit sendTipSignal(tip);

    // 2. 如果选择「弹窗提示」，弹出非阻塞弹窗
    if (ui->tanchuangtishi->isChecked()) {
        // 创建非阻塞弹窗（使用Qt::WA_DeleteOnClose避免内存泄漏）
        QMessageBox* msgBox = new QMessageBox(QMessageBox::Information, "提示", tip, QMessageBox::Ok, this);
        msgBox->setAttribute(Qt::WA_DeleteOnClose); // 关闭时自动删除
        msgBox->setModal(false); // 非模态，不阻塞倒计时
        msgBox->show();
    }

    // 临时日志（可删除）
    qDebug() << "[休息提示] " << tip;
}

// 添加任务到xx01-xx07容器（同时同步到任务列表）
void zi_LHS_xiuxitishi::addToXXList(int xxIndex, const QString& taskName, const QTime& taskTime)
{
    if (xxIndex >= 0 && xxIndex < 7 && !taskName.isEmpty()) {
        // 添加到xx容器
        m_xxLists[xxIndex].append({ taskName, taskTime });
        // 同步到任务列表（用于实时监控）
        m_taskList.append({ taskName, taskTime });
    }
}

// 刷新预设安排界面：显示xx01-xx07的任务，无数据显示「暂无安排」
void zi_LHS_xiuxitishi::refreshYusheAnpai()
{
    QString anpaiText = "今日时间安排：\n\n";
    bool hasTask = false;

    // 遍历xx01-xx07容器，拼接任务文本
    for (int i = 0; i < 7; i++) {
        if (!m_xxLists[i].isEmpty()) {
            hasTask = true;
            anpaiText += QString("xx0%1：").arg(i + 1);

            // 拼接当前xx容器的所有任务
            for (int j = 0; j < m_xxLists[i].size(); j++) {
                const auto& task = m_xxLists[i][j];
                anpaiText += QString("%1（%2）").arg(task.taskName).arg(task.taskTime.toString("HH:mm"));
                if (j != m_xxLists[i].size() - 1) {
                    anpaiText += "、";
                }
            }
            anpaiText += "\n";
        }
    }

    QLabel* labContent = ui->yusheanpai->findChild<QLabel*>("lab_anpai_content");
    if (labContent) { // 判空避免空指针
        labContent->setText(hasTask ? anpaiText : "今日暂无安排");
        // 可选：设置QLabel自动换行和对齐方式（代码层兜底）
        labContent->setWordWrap(true);
        labContent->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    }
    else {
        qWarning() << "未找到yusheanpai内部的lab_anpai_content控件！";
    }

    // 同步内容到主界面tixingxiang（先清空，再赋值）
    emit sendTipSignal(anpaiText);

    //ui->yusheanpai->setText(hasTask ? anpaiText : "今日暂无安排");
}

// 发送提示到主界面：通过信号传递，更新主界面tixingxiang
/*void zi_LHS_xiuxitishi::sendTipToMain(const QString& tip)
{
    // 1. 发送返回主界面信号（让主界面显示）
    //emit backToMain();

    // 2. 扩展信号：实际项目中需在头文件添加信号声明
    // emit sendTipSignal(tip); 
    // 主界面绑定信号后调用：ui->tixingxiang->append(tip);

    // 临时提示（实际项目删除，用上述信号替代）
    qDebug() << "[休息提示] " << tip;
}*/

void zi_LHS_xiuxitishi::on_fanhui_clicked()
{
    emit fanhuiClicked(); // 触发返回信号
    this->hide(); // 隐藏休息提示窗口
}

// 析构函数：释放资源
zi_LHS_xiuxitishi::~zi_LHS_xiuxitishi()
{
    // 停止计时器
    if (m_countdownTimer->isActive()) {
        m_countdownTimer->stop();
    }
    if (m_taskCheckTimer->isActive()) {
        m_taskCheckTimer->stop();
    }

    // 释放指针资源
    delete m_countdownTimer;
    delete m_taskCheckTimer;
    delete ui;
}