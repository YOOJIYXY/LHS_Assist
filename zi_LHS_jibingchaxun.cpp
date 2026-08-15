#include "zi_LHS_jibingchaxun.h"
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDebug>

zi_LHS_jibingchaxun::zi_LHS_jibingchaxun(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    // 初始化网络管理器
    m_netMgr = new QNetworkAccessManager(this);
    connect(m_netMgr, &QNetworkAccessManager::finished, this, &zi_LHS_jibingchaxun::onNetReply);

    // 初始隐藏"看不懂"标签
    ui.kanyi->hide();

    // 清空文本框
    ui.miaoshu->clear();
    ui.jianyi->clear();
    ui.yufang->clear();
}

zi_LHS_jibingchaxun::~zi_LHS_jibingchaxun()
{
    delete m_netMgr;
}

// 查询按钮点击
void zi_LHS_jibingchaxun::on_chaxun_clicked()
{
    QString diseaseName = ui.bingname->text().trimmed();

    if (diseaseName.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入疾病名称！");
        return;
    }

    // 清空之前的显示
    ui.miaoshu->clear();
    ui.jianyi->clear();
    ui.yufang->clear();
    ui.kanyi->hide();

    // 构建API请求URL
    QString apiUrl = QString("https://v2.xxapi.cn/api/disease?word=%1").arg(diseaseName);
    QNetworkRequest request;
    request.setUrl(QUrl(apiUrl));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // 发送GET请求
    m_netMgr->get(request);
}

// 返回按钮点击
void zi_LHS_jibingchaxun::on_tuichu_clicked()
{
    emit fanhuiClicked();
    this->hide();
}

// 网络请求回调
void zi_LHS_jibingchaxun::onNetReply(QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::warning(this, "错误", "网络请求失败：" + reply->errorString());
        ui.kanyi->show();
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    // 解析JSON响应
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, "错误", "返回数据格式错误");
        ui.kanyi->show();
        return;
    }

    QJsonObject jsonObj = doc.object();

    // 检查返回码
    int code = jsonObj["code"].toInt();
    if (code != 200) {
        QString msg = jsonObj["msg"].toString();
        QMessageBox::warning(this, "查询失败", msg);
        ui.kanyi->show();
        return;
    }

    // 获取data数组
    QJsonArray dataArray = jsonObj["data"].toArray();

    if (dataArray.isEmpty()) {
        QMessageBox::information(this, "提示", "未查询到该疾病信息");
        ui.kanyi->show();
        return;
    }

    // 获取第一个疾病信息
    QJsonObject diseaseObj = dataArray[0].toObject();

    // 1. 疾病描述 (desc)
    QString desc = diseaseObj["desc"].toString();
    ui.miaoshu->setPlainText(desc);

    // 2. 建议用药 (recommand_drug)
    QJsonArray drugArray = diseaseObj["recommand_drug"].toArray();
    QString drugText;
    for (int i = 0; i < drugArray.size(); ++i) {
        drugText += QString("%1. %2\n").arg(i + 1).arg(drugArray[i].toString());
    }
    if (drugText.isEmpty()) {
        drugText = "暂无推荐用药信息";
    }
    ui.jianyi->setPlainText(drugText);

    // 3. 预防措施 (prevent)
    QString prevent = diseaseObj["prevent"].toString();
    ui.yufang->setPlainText(prevent);

    // 隐藏"看不懂"标签
    ui.kanyi->hide();
}