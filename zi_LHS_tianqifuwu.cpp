#include "zi_LHS_tianqifuwu.h"
#include <QMessageBox>
#include <QDebug> // 调试输出
#include <QtWidgets/QLabel>

zi_LHS_tianqifuwu::zi_LHS_tianqifuwu(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    // 核心修复：开启QLabel自动换行，避免长文本截断
    ui.jianyi->setWordWrap(true);
    ui.yuju->setWordWrap(true);
    ui.qita->setWordWrap(true);
    // 设置文本左对齐，提升可读性
    ui.jianyi->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    ui.yuju->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    ui.qita->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    // 扩大显示区域（可选，根据UI调整）
    ui.jianyi->setMinimumWidth(400);
    ui.yuju->setMinimumWidth(400);
    ui.qita->setMinimumWidth(400);
}

zi_LHS_tianqifuwu::~zi_LHS_tianqifuwu()
{}

// 设置基础天气数据
void zi_LHS_tianqifuwu::setWeatherData(const QString& city, const QString& weatherInfo) {
    ui.chengshi->setText(city);
    ui.tianqi->setText(weatherInfo);
}

// 新增：设置天气提示信息到对应部件
void zi_LHS_tianqifuwu::setWeatherTips(const QString& dressAdvice, const QString& rainTool, const QString& otherTips) {
    // 调试输出：确认数据传入窗口
    qDebug() << "窗口接收穿衣建议：" << dressAdvice;
    qDebug() << "窗口接收雨具提示：" << rainTool;
    qDebug() << "窗口接收其他注意：" << otherTips;

    ui.jianyi->setText(dressAdvice);   // 穿衣建议传入jianyi
    ui.yuju->setText(rainTool);       // 雨具提示传入yuju
    ui.qita->setText(otherTips);      // 其他注意事项传入qita

    // 强制刷新UI，确保文本立即显示
    ui.jianyi->repaint();
    ui.yuju->repaint();
    ui.qita->repaint();
}

// 退出按钮槽函数
void zi_LHS_tianqifuwu::on_tuichu_clicked() {
    emit fanhuiClicked();
    this->hide();
}