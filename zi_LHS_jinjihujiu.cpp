#include "zi_LHS_jinjihujiu.h"
#include "DbHelper.h"  // 用于获取用户姓名
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QKeyEvent>
#include <QKeySequence>
#include <QCoreApplication>
#include <QDateTime>
#include <QUrlQuery>
#include <QDebug>

// 热门快捷键列表（可根据需要扩展）
static const QStringList HOT_KEYS = {
    "Ctrl+C", "Ctrl+V", "Ctrl+X", "Ctrl+Z", "Ctrl+A",
    "Ctrl+S", "Ctrl+F", "Alt+F4", "Ctrl+Alt+Del", "Ctrl+Shift+Esc"
};

// 短信API配置（请根据实际申请的值修改）
//static const QString SMS_API_URL = "https://gyytz.market.alicloudapi.com/sms/send_sms";
static const QString SMS_API_URL = "https://gyytz.market.alicloudapi.com/sms/smsSend";
//static const QString SMS_API_URL = "https://dfsns.market.alicloudapi.com/sms/send_sms";
static const QString APP_CODE = "a7a0685a3c88472083d9af904de56308";
//static const QString SMS_SIGN_ID = "2e65b1bb3d054466b82f0c9d125465e2";   // 请替换为您的签名ID
//static const QString TEMPLATE_ID = "908e94ccf08b4476ba6c876d13f084ad";   // 请替换为您的模板ID
static const QString TEMPLATE_ID = "CST_ptdie100";
// 模板参数名称，需与模板中定义的变量一致
static const QString TEMPLATE_PARAM_NAME = "name";
static const QString TEMPLATE_PARAM_TIME = "time";
static const QString TEMPLATE_PARAM_ADDRESS = "address";

zi_LHS_jinjihujiu::zi_LHS_jinjihujiu(QWidget* parent)
    : QWidget(parent), m_editingShortcut(false)
{
    ui.setupUi(this);

    // 初始化网络管理器
    m_netMgr = new QNetworkAccessManager(this);
    connect(m_netMgr, &QNetworkAccessManager::finished, this, &zi_LHS_jinjihujiu::onNetReply);

    // 默认隐藏联系人面板
    ui.frame_2->hide();

    // 安装事件过滤器到快捷键输入框
    ui.shuruanjian->installEventFilter(this);
    ui.shuruanjian->setReadOnly(true); // 初始只读

    // 默认开启快捷键功能（jinji01默认选中），相关控件启用
    on_jinji01_toggled(true);
}

void zi_LHS_jinjihujiu::setLoginAccount(const QString& account)
{
    m_loginAccount = account;
    loadShortcutFromFile(); // 进入界面时加载已保存的快捷键
}

bool zi_LHS_jinjihujiu::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == ui.shuruanjian && event->type() == QEvent::KeyPress && m_editingShortcut)
    {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->isAutoRepeat())
            return true;

        int key = keyEvent->key();
        Qt::KeyboardModifiers mods = keyEvent->modifiers();

        if (key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt || key == Qt::Key_Meta)
            return true;

        QString combo = QKeySequence(key | mods).toString();
        if (combo.isEmpty())
            return true;

        if (m_keySequences.size() < 3)
        {
            m_keySequences.append(combo);
            ui.shuruanjian->setText(m_keySequences.join("+"));
        }
        return true;
    }
    return QWidget::eventFilter(obj, event);
}

void zi_LHS_jinjihujiu::loadShortcutFromFile()
{
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QFile file(filePath);
    if (!file.exists())
        return;

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isObject())
        return;

    QJsonObject obj = doc.object();
    if (obj.contains("shortcut"))
    {
        ui.shuruanjian->setText(obj["shortcut"].toString());
    }
}

// 返回按钮：发射信号并隐藏自己
void zi_LHS_jinjihujiu::on_fanhui_clicked()
{
    emit fanhuiClicked();
    hide();
}

// 开启快捷键功能：启用相关控件
void zi_LHS_jinjihujiu::on_jinji01_toggled(bool checked)
{
    if (checked)
    {
        ui.shuruanjian->setEnabled(true);
        ui.xiugai->setEnabled(true);
        ui.querenanjian->setEnabled(true);
        // 如果正在编辑，保持可编辑状态；否则只读
        if (!m_editingShortcut)
            ui.shuruanjian->setReadOnly(true);
    }
}

// 关闭快捷键功能：禁用相关控件，并强制退出编辑状态
void zi_LHS_jinjihujiu::on_jinji02_toggled(bool checked)
{
    if (checked)
    {
        ui.shuruanjian->setEnabled(false);
        ui.xiugai->setEnabled(false);
        ui.querenanjian->setEnabled(false);
        // 强制结束编辑
        m_editingShortcut = false;
        ui.shuruanjian->setReadOnly(true);
    }
}

// 三点按钮：切换联系人面板显示/隐藏，显示时加载数据
void zi_LHS_jinjihujiu::on_sandian_clicked()
{
    if (ui.frame_2->isVisible())
        ui.frame_2->hide();
    else
    {
        loadContactsFromFile(); // 显示前加载数据
        ui.frame_2->show();
    }
}

// 定位按钮：请求高德IP定位
void zi_LHS_jinjihujiu::on_dingwei_clicked()
{
    QString url = QString("https://restapi.amap.com/v3/ip?key=%1").arg(qEnvironmentVariable("AMAP_WEATHER_KEY"));
    m_netMgr->get(QNetworkRequest(QUrl(url)));
}

// 网络请求回调
void zi_LHS_jinjihujiu::onNetReply(QNetworkReply* reply)
{
    if (reply->property("type") == "sms")
    {
        // 处理短信发送结果
        bool success = false;
        if (reply->error() == QNetworkReply::NoError)
        {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isNull() && doc.isObject())
            {
                QJsonObject obj = doc.object();
                // 根据实际API返回判断成功，假设code为0表示成功
                int code = obj["code"].toInt(-1);
                if (code == 0)
                {
                    success = true;
                }
                else
                {
                    qDebug() << "短信发送失败，返回码：" << code << "，消息：" << obj["msg"].toString();
                }
            }
            else
            {
                qDebug() << "短信发送返回非JSON：" << data;
            }
        }
        else
        {
            qDebug() << "短信发送网络错误：" << reply->errorString();
        }

        if (success)
            m_smsSuccessCount++;

        m_smsPendingCount--;

        if (m_smsPendingCount == 0)
        {
            // 所有请求完成
            if (m_smsSuccessCount <= 0)
            {
                QMessageBox::information(this, "提示", "发送求助信息成功");
            }
            else
            {
                QMessageBox::critical(this, "错误", "所有短信发送失败，请检查网络或API配置。");
            }
        }


        reply->deleteLater();
        return;
    }

    // 原有的定位处理
    if (reply->error() != QNetworkReply::NoError)
    {
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();

    if (obj.contains("city"))
    {
        QString city = obj["city"].toString();
        ui.weizhi->setText(city);
    }

    reply->deleteLater();
}

// 修改快捷键按钮：开始编辑
void zi_LHS_jinjihujiu::on_xiugai_clicked()
{
    // 只有在快捷键功能开启时才允许编辑
    if (!ui.jinji01->isChecked())
        return;

    m_editingShortcut = true;
    m_keySequences.clear();
    ui.shuruanjian->clear();
    ui.shuruanjian->setReadOnly(false);
    ui.shuruanjian->setFocus();
}

// 确认快捷键按钮：保存快捷键到文件
void zi_LHS_jinjihujiu::on_querenanjian_clicked()
{
    if (!ui.jinji01->isChecked())
        return;

    QString shortcut = ui.shuruanjian->text().trimmed();
    if (shortcut.isEmpty())
    {
        QMessageBox::warning(this, "提示", "快捷键不能为空！");
        return;
    }

    // 检查是否为热门快捷键
    if (isHotKey(shortcut))
    {
        QMessageBox::warning(this, "设置无效", "该快捷键组合为常用系统快捷键，请重新设置！");
        return;
    }

    // 保存到文件
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QDir dir;
    dir.mkpath(QCoreApplication::applicationDirPath() + "/Qiuzhu"); // 创建文件夹

    QJsonObject rootObj;
    QFile file(filePath);
    if (file.exists())
    {
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QByteArray jsonData = file.readAll();
            file.close();
            QJsonDocument doc = QJsonDocument::fromJson(jsonData);
            if (!doc.isNull() && doc.isObject())
                rootObj = doc.object();
        }
    }

    // 更新快捷键字段
    rootObj["shortcut"] = shortcut;

    // 写回文件
    if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        QJsonDocument doc(rootObj);
        file.write(doc.toJson());
        file.close();
        QMessageBox::information(this, "成功", "快捷键保存成功！");

        // 发射信号，通知主窗口更新全局热键
        emit hotKeyChanged(shortcut);
    }
    else
    {
        QMessageBox::critical(this, "错误", "无法保存文件！");
    }

    // 结束编辑状态
    m_editingShortcut = false;
    ui.shuruanjian->setReadOnly(true);
}

// 判断是否为热门快捷键
bool zi_LHS_jinjihujiu::isHotKey(const QString& combo)
{
    return HOT_KEYS.contains(combo);
}

// 从文件加载联系人信息到frame_2中的输入框
void zi_LHS_jinjihujiu::loadContactsFromFile()
{
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QFile file(filePath);
    if (!file.exists())
        return;

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isObject())
        return;

    QJsonObject obj = doc.object();

    // 加载联系人信息（假设contacts是一个数组，每个元素为字符串）
    if (obj.contains("contacts") && obj["contacts"].isArray())
    {
        QJsonArray contacts = obj["contacts"].toArray();
        if (contacts.size() >= 1)
            ui.lineEdit_4->setText(contacts[0].toString());
        if (contacts.size() >= 2)
            ui.lineEdit_5->setText(contacts[1].toString());
        if (contacts.size() >= 3)
            ui.lineEdit_6->setText(contacts[2].toString());
    }

    // 加载位置信息
    if (obj.contains("location"))
        ui.weizhi->setText(obj["location"].toString());

    // 加载详细地址
    if (obj.contains("address"))
        ui.lineEdit_2->setText(obj["address"].toString());
}

// 保存所有信息（快捷键+联系人+位置）到文件
void zi_LHS_jinjihujiu::saveAllToFile()
{
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QDir dir;
    dir.mkpath(QCoreApplication::applicationDirPath() + "/Qiuzhu");

    QJsonObject rootObj;
    QFile file(filePath);
    if (file.exists())
    {
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QByteArray jsonData = file.readAll();
            file.close();
            QJsonDocument doc = QJsonDocument::fromJson(jsonData);
            if (!doc.isNull() && doc.isObject())
                rootObj = doc.object(); // 保留原有所有字段（包括快捷键）
        }
    }

    // 更新联系人信息（作为数组）
    QJsonArray contacts;
    contacts.append(ui.lineEdit_4->text());
    contacts.append(ui.lineEdit_5->text());
    contacts.append(ui.lineEdit_6->text());
    rootObj["contacts"] = contacts;

    // 更新位置和详细地址
    rootObj["location"] = ui.weizhi->text();
    rootObj["address"] = ui.lineEdit_2->text();

    // 写回文件（shortcut字段因已存在于rootObj中，会自动保留）
    if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        QJsonDocument doc(rootObj);
        file.write(doc.toJson());
        file.close();
    }
}

// 确定按钮：保存联系人信息并隐藏面板
void zi_LHS_jinjihujiu::on_queding_clicked()
{
    saveAllToFile();
    ui.frame_2->hide();
}

// 取消按钮：隐藏面板，不保存
void zi_LHS_jinjihujiu::on_quxiao_clicked()
{
    ui.frame_2->hide();
}

// 发送紧急求助短信（公共方法）
//void zi_LHS_jinjihujiu::sendEmergencySMS()
//{
//    // 1. 前置检查：功能是否开启
//    if (!ui.jinji01->isChecked()) {
//        QMessageBox::warning(this, "提示", "紧急求助功能未开启，请先开启。");
//        return;
//    }
//
//    // 2. 只读取电话号码
//    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
//    QFile file(filePath);
//    if (!file.exists()) {
//        QMessageBox::warning(this, "提示", "未找到联系人信息，请先设置紧急联系人。");
//        return;
//    }
//    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
//        QMessageBox::warning(this, "提示", "无法读取联系人文件。");
//        return;
//    }
//
//    QByteArray jsonData = file.readAll();
//    file.close();
//
//    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
//    if (doc.isNull() || !doc.isObject()) {
//        QMessageBox::warning(this, "提示", "联系人文件格式错误。");
//        return;
//    }
//
//    QJsonArray contacts = doc.object()["contacts"].toArray();
//
//    // 3. 构建固定参数（确保与您的模板变量匹配）
//    // 假设模板有两个变量：**code** 和 **minute**
//    QString rawParam = "**code**:123456,**minute**:5";
//    QByteArray encodedParam = QUrl::toPercentEncoding(rawParam);
//
//    // 4. 循环发送
//    m_smsPendingCount = 0;
//    m_smsSuccessCount = 0;
//
//    for (int i = 0; i < contacts.size(); ++i) {
//        QString mobile = contacts[i].toString().trimmed();
//        if (mobile.isEmpty()) continue;
//
//        m_smsPendingCount++;
//
//        // 使用正确的 API 路径 /sms/smsSend
//        QString urlStr = QString("https://gyytz.market.alicloudapi.com/sms/smsSend?mobile=%1&param=%2&templateId=%3&smsSignId=%4")
//            .arg(mobile)
//            .arg(QString::fromUtf8(encodedParam))
//            .arg("908e94ccf08b4476ba6c876d13f084ad")  // 测试模板ID
//            .arg("2e65b1bb3d054466b82f0c9d125465e2"); // 测试签名ID
//
//        QUrl url(urlStr);
//        QNetworkRequest request(url);
//        request.setRawHeader("Authorization", "APPCODE a7a0685a3c88472083d9af904de56308");
//
//        QNetworkReply* reply = m_netMgr->post(request, QByteArray());
//        reply->setProperty("type", "sms");
//        reply->setProperty("mobile", mobile);
//    }
//
//    if (m_smsPendingCount == 0) {
//        QMessageBox::warning(this, "提示", "没有有效的联系人号码。");
//    }
//}
void zi_LHS_jinjihujiu::sendEmergencySMS()
{
    // --- 1. 前置检查：紧急求助功能是否开启 ---
    if (!ui.jinji01->isChecked()) {
        QMessageBox::warning(this, "提示", "紧急求助功能未开启，请先开启。");
        return;
    }

    // --- 2. 读取电话号码（contacts数组）---
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QFile file(filePath);
    if (!file.exists()) {
        QMessageBox::warning(this, "提示", "未找到联系人信息，请先设置紧急联系人。");
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "提示", "无法读取联系人文件。");
        return;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isObject()) {
        QMessageBox::warning(this, "提示", "联系人文件格式错误。");
        return;
    }

    QJsonObject obj = doc.object();
    QJsonArray contacts = obj["contacts"].toArray();

    // --- 3. 官方示例中的固定参数（测试ID）---
    const QString API_URL = "https://gyytz.market.alicloudapi.com/sms/smsSend";
    const QString APPCODE = "a7a0685a3c88472083d9af904de56308";   // 你的AppCode
    const QString TEMPLATE_ID = "908e94ccf08b4476ba6c876d13f084ad"; // 官方测试模板ID
    const QString SMS_SIGN_ID = "2e65b1bb3d054466b82f0c9d125465e2"; // 官方测试签名ID

    // 构造模板变量（例如验证码995995，有效期5分钟）
    QString paramValue = QString("**code**:%1,**minute**:%2").arg("995995").arg("5");
    QByteArray encodedParam = QUrl::toPercentEncoding(paramValue); // 编码后：%2A%2Acode%2A%2A%3A995995%2C%2A%2Aminute%2A%2A%3A5

    // --- 4. 循环发送给所有联系人 ---
    m_smsPendingCount = 0;
    m_smsSuccessCount = 0;

    for (int i = 0; i < contacts.size(); ++i) {
        QString mobile = contacts[i].toString().trimmed();
        if (mobile.isEmpty()) continue;

        m_smsPendingCount++;

        // 按照官方示例：将参数全部拼接到URL的Query中
        QUrl url(API_URL);
        QUrlQuery query;
        query.addQueryItem("mobile", mobile);
        query.addQueryItem("templateId", TEMPLATE_ID);
        query.addQueryItem("smsSignId", SMS_SIGN_ID);
        query.addQueryItem("param", QString::fromUtf8(encodedParam));
        url.setQuery(query);

        QNetworkRequest request(url);
        // 官方示例中body为空，可以不设置Content-Type；但有些网关要求必须设置
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded; charset=UTF-8");
        request.setRawHeader("Authorization", "APPCODE " + APPCODE.toUtf8());

        // 发起POST请求，body为空（与官方示例一致）
        QNetworkReply* reply = m_netMgr->post(request, QByteArray());
        reply->setProperty("type", "sms");
        reply->setProperty("mobile", mobile);
    }

    if (m_smsPendingCount == 0) {
        QMessageBox::warning(this, "提示", "没有有效的联系人号码。");
    }
}
// 构建短信内容（用于日志或显示，实际发送使用模板参数）
QString zi_LHS_jinjihujiu::buildSmsContent()
{
    QVariantMap userInfo = DbHelper::getUserInfo(m_loginAccount);
    QString name = userInfo["name"].toString();
    if (name.isEmpty())
        name = m_loginAccount;

    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
    QFile file(filePath);
    QString location, address;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QByteArray jsonData = file.readAll();
        file.close();
        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (!doc.isNull() && doc.isObject())
        {
            QJsonObject obj = doc.object();
            location = obj["location"].toString();
            address = obj["address"].toString();
        }
    }

    QString fullAddress = location;
    if (!address.isEmpty())
    {
        if (!fullAddress.isEmpty())
            fullAddress += " ";
        fullAddress += address;
    }
    if (fullAddress.isEmpty())
        fullAddress = "未知地点";

    QString timeStr = getCurrentDateTime();

    return QString("【健康助手紧急求助】用户%1于%2在%3发出求救信号，请立即联系120或协助报警！")
        .arg(name).arg(timeStr).arg(fullAddress);
}

QString zi_LHS_jinjihujiu::getCurrentDateTime()
{
    return QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
}

zi_LHS_jinjihujiu::~zi_LHS_jinjihujiu()
{
}
