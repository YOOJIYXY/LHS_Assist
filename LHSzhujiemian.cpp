#include "LHSzhujiemian.h"
#include "DbHelper.h"
#include <QDate>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QCloseEvent>
#include "GlobalHotkeyFilter.h"
#include <QDebug> //调试输出

LHSzhujiemian::LHSzhujiemian(QWidget* parent)
    : QMainWindow(parent),
    m_totalSec(0),
    m_timer(new QTimer(this)),
    m_netMgr(new QNetworkAccessManager(this)),
    m_restWin(nullptr),
    //m_manualWin(nullptr),
    // 初始化缓存变量
    m_dressAdvice(""),
    m_rainTool(""),
    m_otherTips("")
{
    ui.setupUi(this);

    // 初始状态配置
    ui.framexinxi->hide();
    ui.framemima->hide();
    ui.chushimima->setEnabled(false); // 初始密码不可编辑

    // 信号槽绑定
    connect(m_timer, &QTimer::timeout, this, &LHSzhujiemian::updateTimer);
    connect(m_netMgr, &QNetworkAccessManager::finished, this, &LHSzhujiemian::onNetReply);
    // 初始化日期（本地日期）
    QString currDate = QDate::currentDate().toString("yyyy/MM/dd");
    ui.riqi->setText(currDate);
    ui.dengluriqi->setText(currDate);
    ui.guanli->setVisible(false);
    connect(ui.shuxiu, &QAction::triggered, this, [=]() {
        ui.guanli->setVisible(true);   // 显示管理员登录框
        ui.guanlimima->clear();        // 清空密码
        ui.wenzi->setText("请输入管理员密码"); // 恢复提示
        });
    // 连接 lastpb 按钮
    connect(ui.lastpb, &QPushButton::clicked, this, &LHSzhujiemian::on_lastpb_clicked);

    // 检查网络状态
    checkNetwork();
}

// 设置登录账号并加载用户信息
void LHSzhujiemian::setLoginAccount(const QString& account) {
    m_loginAccount = account;
    QVariantMap userInfo = DbHelper::getUserInfo(account);
    ui.dengludezhanghao->setText(account);
    ui.yonghumingcheng->setText(userInfo["name"].toString());
    ui.xingbie->setText(userInfo["sex"].toString());
    ui.nianling->setText(userInfo["age"].toString());

    refreshTodayEvents();
    m_timer->start(1000);

    // 新增：加载紧急呼救快捷键并注册全局热键
    QString filePath = QCoreApplication::applicationDirPath() + "/Qiuzhu/" + account + "_qiuzhu.txt";
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QByteArray data = file.readAll();
        file.close();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isNull() && doc.isObject()) {
            QString shortcut = doc.object()["shortcut"].toString();
            if (!shortcut.isEmpty()) {
                GlobalHotkeyFilter::instance()->setHotKey(shortcut);
            }
        }
    }
}

void LHSzhujiemian::onGlobalHotkeyTriggered()
{
    // 如果紧急呼救窗口未创建，则创建（但不必显示）
    if (m_jinjiWin == nullptr) {
        m_jinjiWin = new zi_LHS_jinjihujiu(this);
        connect(m_jinjiWin, &zi_LHS_jinjihujiu::fanhuiClicked, this, [=]() {
            m_jinjiWin->hide();
            this->show();
            });
        connect(m_jinjiWin, &zi_LHS_jinjihujiu::destroyed, this, [=]() {
            m_jinjiWin = nullptr;
            });
        // 连接快捷键变更信号，用于更新全局热键
        connect(m_jinjiWin, &zi_LHS_jinjihujiu::hotKeyChanged, this, [=](const QString& shortcut) {
            GlobalHotkeyFilter::instance()->setHotKey(shortcut);
            });
        m_jinjiWin->setLoginAccount(m_loginAccount);
    }

    // 调用发送短信函数
    m_jinjiWin->sendEmergencySMS();
}

// 计时器更新（时:分:秒）
void LHSzhujiemian::updateTimer() {
    m_totalSec++;
    int h = m_totalSec / 3600;
    int m = (m_totalSec % 3600) / 60;
    int s = m_totalSec % 60;
    ui.jishiqi->setText(QString("%1:%2:%3")
        .arg(h, 2, 10, QChar('0'))
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0')));
}

// 网络状态检查
void LHSzhujiemian::checkNetwork() {
    QNetworkRequest req(QUrl("http://www.baidu.com"));
    m_netMgr->head(req); // 轻量HEAD请求
}

// 网络请求回调（联网状态/定位/天气）
void LHSzhujiemian::onNetReply(QNetworkReply* reply) {
    // --- 打印基本错误信息（无论何种请求）---
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "网络请求出错:" << reply->errorString();
        qDebug() << "HTTP 状态码:" << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        ui.wifizhuangtai->setText(QStringLiteral("未联网"));
        ui.wifizhuangtai->setStyleSheet("color: red;");
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QString jsonStr = QString::fromUtf8(data);
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    QJsonObject obj = doc.object();

    // 根据请求 URL 判断是哪种请求（更可靠的方式）
    QString url = reply->url().toString();
    qDebug() << "收到回复，URL:" << url;
    qDebug() << "原始返回数据:" << jsonStr;

    // 定位请求回调（高德 IP 定位）
    if (url.contains("restapi.amap.com/v3/ip")) {
        QString city = "北京"; // 默认城市
        QString adcode = "110000"; // 默认城市代码（北京）

        if (obj.contains("city")) {
            QJsonValue cityValue = obj["city"];
            // 处理 city 字段可能是数组或字符串的情况
            if (cityValue.isArray()) {
                QJsonArray cityArray = cityValue.toArray();
                if (!cityArray.isEmpty() && cityArray.at(0).isString()) {
                    city = cityArray.at(0).toString();
                }
            }
            else if (cityValue.isString()) {
                city = cityValue.toString();
            }

            QJsonValue adcodeValue = obj["adcode"];
            if (adcodeValue.isArray()) {
                QJsonArray adcodeArray = adcodeValue.toArray();
                if (!adcodeArray.isEmpty() && adcodeArray.at(0).isString()) {
                    adcode = adcodeArray.at(0).toString();
                }
            }
            else if (adcodeValue.isString()) {
                adcode = adcodeValue.toString();
            }

            // 如果解析出的城市名称为空，则使用默认值
            if (city.isEmpty()) {
                qDebug() << "IP定位返回的城市为空，将使用默认城市:" << city;
            }
            else {
                qDebug() << "成功解析IP定位城市:" << city << ", adcode:" << adcode;
            }
        }
        else {
            qDebug() << "IP定位返回数据异常，未找到 city 字段，将使用默认城市:" << city;
        }

        ui.chengshi->setText(city);
        // 请求天气
        QString weatherUrl = QString("https://restapi.amap.com/v3/weather/weatherInfo?key=%1&city=%2&extensions=base")
                                 .arg(qEnvironmentVariable("AMAP_WEATHER_KEY"), adcode);
        m_netMgr->get(QNetworkRequest(QUrl(weatherUrl)));
    }
    // 天气请求回调
    else if (url.contains("restapi.amap.com/v3/weather/weatherInfo")) {
        // ... （此处为原有的天气数据处理逻辑，保持不变）...
        if (obj.contains("lives")) {
            QJsonArray lives = obj["lives"].toArray();
            if (!lives.isEmpty()) {
                QJsonObject weatherObj = lives[0].toObject();
                QString city = weatherObj["city"].toString();
                QString weatherInfo = parseWeatherInfo(weatherObj);

                QString dressAdvice, rainTool, otherTips;
                generateWeatherTips(weatherObj, dressAdvice, rainTool, otherTips);

                m_dressAdvice = dressAdvice;
                m_rainTool = rainTool;
                m_otherTips = otherTips;

                qDebug() << "生成穿衣建议：" << m_dressAdvice;
                qDebug() << "生成雨具提示：" << m_rainTool;
                qDebug() << "生成其他注意：" << m_otherTips;

                ui.tianqi->setText(weatherInfo);

                if (m_weatherWin != nullptr) {
                    m_weatherWin->setWeatherData(city, weatherInfo);
                    m_weatherWin->setWeatherTips(m_dressAdvice, m_rainTool, m_otherTips);
                }
            }
            else {
                qDebug() << "天气 API 返回的 lives 数组为空";
            }
        }
        else {
            qDebug() << "天气 API 返回数据中不包含 lives 字段:" << jsonStr;
        }
    }
    // 联网状态回调（原来的 else 部分）
    else {
        ui.wifizhuangtai->setText("YES");
        ui.wifizhuangtai->setStyleSheet("color: black;");
        ui.dingwei->setEnabled(true);
    }

    reply->deleteLater();
}

// 密码校验（复用注册页规则：6-16位）
bool LHSzhujiemian::validateMima(const QString& pwd) {
    return pwd.length() >= 6 && pwd.length() <= 16;
}

QString LHSzhujiemian::getAnpaiTxtPath() {
    if (m_loginAccount.isEmpty()) return "";
    // 和生活安排窗口的路径保持一致：Anpai/账号.txt
    QDir anpaiDir(QCoreApplication::applicationDirPath() + "/Anpai");
    return anpaiDir.absolutePath() + "/" + m_loginAccount + ".txt";
}

QString LHSzhujiemian::getTodayEventsFromTxt() {
    QString txtPath = getAnpaiTxtPath();
    if (txtPath.isEmpty() || !QFile::exists(txtPath)) {
        return "今日暂无安排"; // 文件不存在时的默认提示
    }

    QFile file(txtPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "读取安排文件失败：" << file.errorString();
        return "今日暂无安排";
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8); // Qt6 编码设置
#endif
    QString todayDate = QDate::currentDate().toString("yyyy/MM/dd");
    QString todayEvents;
    bool hasEvent = false;

    // 逐行读取匹配当天日期
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.startsWith(todayDate)) {
            todayEvents += line + "\n"; // 拼接所有当天事件
            hasEvent = true;
        }
    }
    file.close();

    return hasEvent ? todayEvents.trimmed() : "今日暂无安排";
}

void LHSzhujiemian::refreshTodayEvents() {
    QString todayEvents = getTodayEventsFromTxt();
    ui.shijianxiang->setPlainText(todayEvents); // 显示到shijianxiang部件
}

QString LHSzhujiemian::parseWeatherInfo(const QJsonObject& weatherObj) {
    // 从高德API获取核心字段
    QString weather = weatherObj["weather"].toString();       // 天气状况（晴/雨/多云）
    QString temp = weatherObj["temperature"].toString();      // 当前温度
    QString windDir = weatherObj["winddirection"].toString(); // 风向（东/南/西/北）
    QString windPower = weatherObj["windpower"].toString();   // 风力（微风/3级）

    // 拼接温度范围（当前温度±5℃，兼容无范围字段的情况）
    int currTemp = temp.toInt();
    QString tempRange = QString("%1-%2℃").arg(currTemp - 5).arg(currTemp + 5);

    // 拼接风力（风向+风力，如“微风”/“东风3级”）
    QString wind = windPower.isEmpty() ? "微风" : QString("%1%2").arg(windDir).arg(windPower);

    // 最终格式：晴，15-25℃，微风
    return QString("%1，%2，%3").arg(weather).arg(tempRange).arg(wind);
}

// 新增：根据天气数据生成穿衣建议、雨具提示、其他注意事项
void LHSzhujiemian::generateWeatherTips(const QJsonObject& weatherObj,
    QString& dressAdvice,
    QString& rainTool,
    QString& otherTips) {
    // 1. 提取核心数据
    QString weather = weatherObj["weather"].toString();       // 天气（晴/雨/雪/多云）
    int temp = weatherObj["temperature"].toInt();             // 当前气温（℃）
    QString windPower = weatherObj["windpower"].toString();   // 风力（如“3级”/“微风”）

    // 2. 生成穿衣建议（按气温区间划分，详细且不啰嗦）
    if (temp <= 5) {
        dressAdvice = "今日气温较低，建议穿着羽绒服、厚毛衣、加绒裤，搭配围巾、手套、帽子保暖。";
    }
    else if (temp <= 15) {
        dressAdvice = "今日气温偏凉，建议穿着毛衣、夹克、薄棉服，下身搭配牛仔裤或休闲裤。";
    }
    else if (temp <= 25) {
        dressAdvice = "今日气温舒适，建议穿着长袖衬衫、薄外套或卫衣，下身搭配长裤即可。";
    }
    else if (temp <= 30) {
        dressAdvice = "今日气温较高，建议穿着短袖、短裤、薄长裙等清凉透气的衣物。";
    }
    else if (temp > 30) {
        dressAdvice = "今日气温极高，不建议出门，在家中记住打开空调或风扇,小心中暑。";
    }
    else {
        dressAdvice = "今日气温炎热，建议穿着短袖、背心、短裤，选择棉麻材质衣物，注意透气散热。";
    }

    // 3. 生成雨具提示
    if (weather.contains("雨") || weather.contains("雷阵雨") || weather.contains("小雨") || weather.contains("中雨") || weather.contains("大雨")) {
        rainTool = "今日有降雨，建议携带雨伞、雨衣等雨具，出门注意避雨，路滑慢行。";
    }
    else if (weather.contains("雪")) {
        rainTool = "今日有降雪，无需雨具，但建议携带防雪外套，注意保暖。";
    }
    else {
        rainTool = "今日无降水，无需携带雨具。";
    }

    // 4. 生成其他注意事项（仅基于API可获取的信息）
    otherTips = "";
    // 下雪防滑
    if (weather.contains("雪")) {
        otherTips += "今日有降雪，路面易结冰，出行注意防滑，尽量选择防滑鞋；";
    }
    // 高温防晒
    if (temp >= 30) {
        otherTips += "今日气温较高，外出注意防晒，可涂抹防晒霜、佩戴遮阳帽/太阳镜；";
    }
    // 大风提醒
    if (windPower.contains("4级") || windPower.contains("5级") || windPower.contains("6级")) {
        otherTips += "今日风力较大，外出注意防风，高空作业/户外搭建需注意安全；";
    }
    // 雾霾/沙尘（API返回则提示）
    if (weather.contains("雾") || weather.contains("霾") || weather.contains("沙尘")) {
        otherTips += "今日有雾/霾/沙尘，外出佩戴口罩，减少户外活动；";
    }
    // 无特殊情况的默认提示
    if (otherTips.isEmpty()) {
        otherTips = "今日天气无特殊注意事项，出行正常即可。";
    }
    else {
        otherTips.chop(1); // 移除最后一个分号，优化格式
    }
}

// 输入框样式重置/错误
void LHSzhujiemian::resetLineEditStyle(QLineEdit* le) {
    le->setStyleSheet("QLineEdit { border: 1px solid #ccc; }");
}
void LHSzhujiemian::setLineEditErrorStyle(QLineEdit* le) {
    le->setStyleSheet("QLineEdit { border: 1px solid red; color: red; }");
}

// ------------- 按钮点击事件 -------------
// 修改密码按钮
void LHSzhujiemian::on_xiugaimima_clicked() {
    ui.framejinri->hide();
    ui.framemima->show();

    // 加载数据库中的初始密码
    QVariantMap userInfo = DbHelper::getUserInfo(m_loginAccount);
    ui.chushimima->setText(userInfo["mima"].toString());

    // 重置新密码输入框
    ui.xinmima->clear();
    ui.xinmima2->clear();
    resetLineEditStyle(ui.xinmima);
    resetLineEditStyle(ui.xinmima2);
}

// 修改信息按钮
void LHSzhujiemian::on_xiugaixinxi_clicked() {
    ui.framejinri->hide();
    ui.framexinxi->show();

    QVariantMap userInfo = DbHelper::getUserInfo(m_loginAccount);
    // 姓名：数据库 NULL → 空字符串，UI 显示空
    ui.xiugaimingcheng->setText(userInfo["name"].toString());
    // 性别：数据库 NULL → 空字符串，单选按钮均不选中（或默认选中一个）
    QString sex = userInfo["sex"].toString();
    ui.xiugaixingbienan->setChecked(false);
    ui.xiugaixingbienv->setChecked(false);
    if (sex == "男") {
        ui.xiugaixingbienan->setChecked(true);
    }
    else if (sex == "女") {
        ui.xiugaixingbienv->setChecked(true);
    }
    // 年龄：数据库 NULL → 0，UI 显示 0
    ui.xiugainianling->setValue(userInfo["age"].toInt());
}

// 信息修改取消
void LHSzhujiemian::on_xinxiquxiao_clicked() {
    ui.framexinxi->hide();
    if (!ui.framemima->isVisible()) ui.framejinri->show();
}

// 信息修改确认
void LHSzhujiemian::on_xinxiqueren_clicked() {
    QString newName = ui.xiugaimingcheng->text().trimmed();
    // 关键：未选择任何性别 → 空字符串，绑定到数据库为 NULL
    QString newSex = "";
    if (ui.xiugaixingbienan->isChecked()) {
        newSex = "男";
    }
    else if (ui.xiugaixingbienv->isChecked()) {
        newSex = "女";
    }
    int newAge = ui.xiugainianling->value();

    // 调用 DbHelper 更新（空字符串 → QVariant() → 数据库 NULL）
    bool updateOk = DbHelper::updateUserInfo(m_loginAccount, newName, newSex, newAge);
    if (updateOk) {
        // 刷新 UI 显示（数据库 NULL → 空字符串 → 显示 "NULL" 文本）
        QVariantMap updatedInfo = DbHelper::getUserInfo(m_loginAccount);
        ui.yonghumingcheng->setText(updatedInfo["name"].toString().isEmpty() ? "NULL" : updatedInfo["name"].toString());
        ui.xingbie->setText(updatedInfo["sex"].toString().isEmpty() ? "NULL" : updatedInfo["sex"].toString()); // NULL 显示为 "NULL"
        ui.nianling->setText(updatedInfo["age"].toInt() == 0 ? "NULL" : QString::number(updatedInfo["age"].toInt()));

        ui.framexinxi->hide();
        if (!ui.framemima->isVisible()) {
            ui.framejinri->show();
        }
        QMessageBox::information(this, "成功", "用户信息修改保存成功！");
    }
    else {
        QMessageBox::critical(this, "失败", "数据库更新失败，请检查SQL语句或连接！");
    }
}

// 密码修改取消
void LHSzhujiemian::on_mimaquxiao_clicked() {
    ui.framemima->hide();
    if (!ui.framexinxi->isVisible()) ui.framejinri->show();
}

// 密码修改确认
void LHSzhujiemian::on_mimaqueren_clicked() {
    QString newPwd = ui.xinmima->text().trimmed();
    QString newPwd2 = ui.xinmima2->text().trimmed();
    bool isValid = true;

    // 校验新密码
    if (!validateMima(newPwd)) {
        setLineEditErrorStyle(ui.xinmima);
        isValid = false;
    }
    else resetLineEditStyle(ui.xinmima);

    // 校验两次密码一致
    if (newPwd != newPwd2) {
        setLineEditErrorStyle(ui.xinmima2);
        isValid = false;
    }
    else resetLineEditStyle(ui.xinmima2);

    if (!isValid) return;

    // 更新数据库密码
    if (DbHelper::updatePassword(m_loginAccount, newPwd)) {
        QMessageBox::information(this, "Success", "Password updated!");
        ui.framemima->hide();
        if (!ui.framexinxi->isVisible()) ui.framejinri->show();
    }
    else {
        QMessageBox::critical(this, "Error", "Failed to update password!");
    }
}

// 定位按钮（核心修复3：修正网络状态判断）
void LHSzhujiemian::on_dingwei_clicked() {
    // 错误：原代码用"No"（英文），但网络检查显示"未联网"/"YES"
    if (ui.wifizhuangtai->text() == QStringLiteral("未联网")) {
        QMessageBox::warning(this, "警告", "当前无网络连接，无法定位！");
        return;
    }

    // 调用高德IP定位API
    QString locUrl = QString("https://restapi.amap.com/v3/ip?key=%1").arg(qEnvironmentVariable("AMAP_WEATHER_KEY"));
    m_netMgr->get(QNetworkRequest(QUrl(locUrl)));
}

void LHSzhujiemian::on_tuichu_clicked() {
    // 1. 确认退出
    int ret = QMessageBox::question(this, "退出确认", "是否确认退出返回登录界面？",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    // 2. 释放资源
    m_timer->stop(); // 停止计时器
    if (m_restWin != nullptr) {
        delete m_restWin; // 释放休息提示窗口
        m_restWin = nullptr;
    }
    // 清空输入框等UI资源
    ui.xinmima->clear();
    ui.xinmima2->clear();
    ui.xiugaimingcheng->clear();

    // 3. 触发返回登录信号 + 隐藏主界面
    emit backToLogin();
    this->hide();
}

void LHSzhujiemian::on_xiuxitishi_triggered() {
    // 避免重复创建窗口（如果已存在则直接显示）
    if (m_restWin == nullptr) {
        m_restWin = new zi_LHS_xiuxitishi(this); // 设置主界面为父窗口，避免独立弹窗

        // 绑定窗口销毁信号，清空指针
        connect(m_restWin, &zi_LHS_xiuxitishi::destroyed, this, [=]() {
            m_restWin = nullptr;
            });

        // 绑定返回按钮信号（新增）
        connect(m_restWin, &zi_LHS_xiuxitishi::fanhuiClicked, this, [=]() {
            m_restWin->hide(); // 隐藏休息提示窗口
            this->show();      // 显示主界面
            });

        // 绑定backToMain信号（原有）
        connect(m_restWin, &zi_LHS_xiuxitishi::backToMain, this, [=]() {
            m_restWin->hide();
            this->show();
            });

        connect(m_restWin, &zi_LHS_xiuxitishi::sendCountdownInfo, this, [=](QString info) {
            // 追加倒计时信息（带时间戳，更清晰）
            QString timeStamp = QTime::currentTime().toString("HH:mm:ss");
            ui.tixingxiang->append(QString("[%1] 倒计时：%2").arg(timeStamp).arg(info));
            });

        // 绑定任务切换提示信号
        connect(m_restWin, &zi_LHS_xiuxitishi::sendTipSignal, this, [=](QString tip) {
            ui.tixingxiang->clear();
            QString timeStamp = QTime::currentTime().toString("HH:mm:ss");
            ui.tixingxiang->append(QString("[%1] [提示] %2").arg(timeStamp).arg(tip));
            });
    }

    // 显示休息提示窗口（非模态，主界面仍可操作）
    m_restWin->show();
    this->show(); // 确保主界面显示（如果之前隐藏过）
}

void LHSzhujiemian::on_shenghuoanpai_triggered() {
    // 避免重复创建窗口（如果已存在则直接显示）
    if (m_lifeWin == nullptr) {
        m_lifeWin = new zi_LHS_shenghuoanpai(this); // 设置主界面为父窗口，避免独立弹窗

        // 绑定窗口销毁信号，清空指针
        connect(m_lifeWin, &zi_LHS_shenghuoanpai::destroyed, this, [=]() {
            m_lifeWin = nullptr;
            });

        // 绑定返回按钮信号（核心：关联fanhui按钮）
        connect(m_lifeWin, &zi_LHS_shenghuoanpai::fanhuiClicked, this, [=]() {
            m_lifeWin->hide(); // 隐藏生活安排窗口
            this->show();      // 显示主界面
            refreshTodayEvents();
            });
        connect(m_lifeWin, &zi_LHS_shenghuoanpai::anpaiChanged, this, &LHSzhujiemian::refreshTodayEvents);
        m_lifeWin->setLoginAccount(m_loginAccount);
    }

    // 显示生活安排窗口（非模态，主界面仍可操作）
    m_lifeWin->show();
    this->show(); // 确保主界面显示（如果之前隐藏过）
}

// 新增：打开天气服务窗口
void LHSzhujiemian::on_tianqifuwu_triggered() {
    // 避免重复创建窗口
    if (m_weatherWin == nullptr) {
        m_weatherWin = new zi_LHS_tianqifuwu(this);

        // 绑定窗口销毁信号
        connect(m_weatherWin, &zi_LHS_tianqifuwu::destroyed, this, [=]() {
            m_weatherWin = nullptr;
            });

        // 绑定退出按钮信号
        connect(m_weatherWin, &zi_LHS_tianqifuwu::fanhuiClicked, this, [=]() {
            m_weatherWin->hide();
            this->show();
            });

        // 初始化时传入已获取的天气数据
        QString city = ui.chengshi->text();
        QString weatherInfo = ui.tianqi->text();
        m_weatherWin->setWeatherData(city, weatherInfo);

        // 优先使用缓存的提示数据
        if (!m_dressAdvice.isEmpty()) {
            m_weatherWin->setWeatherTips(m_dressAdvice, m_rainTool, m_otherTips);
        }
        else {
            m_weatherWin->setWeatherTips(
                "请点击主界面“定位”按钮获取精准穿衣建议",
                "请点击主界面“定位”按钮获取精准雨具提示",
                "请点击主界面“定位”按钮获取精准注意事项"
            );
        }
    }

    m_weatherWin->show();
    this->show();
}

void LHSzhujiemian::on_yaopinfanghu_triggered() {
    if (m_medicineWin == nullptr) {
        m_medicineWin = new zi_LHS_yaopinfanghu(this);

        // 绑定窗口销毁信号
        connect(m_medicineWin, &zi_LHS_yaopinfanghu::destroyed, this, [=]() {
            m_medicineWin = nullptr;
            });

        // 绑定返回按钮信号
        connect(m_medicineWin, &zi_LHS_yaopinfanghu::fanhuiClicked, this, [=]() {
            m_medicineWin->hide();
            this->show();
            });

        // 设置登录账号
        m_medicineWin->setLoginAccount(m_loginAccount);
    }

    m_medicineWin->show();
    this->show();
}

void LHSzhujiemian::on_lianxiren_triggered() {
    // 避免重复创建窗口
    if (m_contactWin == nullptr) {
        m_contactWin = new zi_LHS_lianxiren(this);

        // 绑定窗口销毁信号
        connect(m_contactWin, &zi_LHS_lianxiren::destroyed, this, [=]() {
            m_contactWin = nullptr;
            });

        // 绑定返回按钮信号
        connect(m_contactWin, &zi_LHS_lianxiren::tuichuClicked, this, [=]() {
            m_contactWin->hide();
            this->show();
            });

        // 设置登录账号
        m_contactWin->setLoginAccount(m_loginAccount);
    }

    m_contactWin->show();
    this->show();
}

void LHSzhujiemian::on_jiankangxinxi_triggered() {
    // 避免重复创建窗口
    if (m_healthWin == nullptr) {
        m_healthWin = new zi_LHS_jiankangxinxi(this);

        // 绑定窗口销毁信号
        connect(m_healthWin, &zi_LHS_jiankangxinxi::destroyed, this, [=]() {
            m_healthWin = nullptr;
            });

        // 绑定返回按钮信号
        connect(m_healthWin, &zi_LHS_jiankangxinxi::tuichuClicked, this, [=]() {
            m_healthWin->hide();
            this->show();
            });

        // 设置登录账号
        m_healthWin->setLoginAccount(m_loginAccount);
    }

    m_healthWin->show();
    this->show();
}

// 在LHSzhujiemian.cpp中添加菜单项触发函数
void LHSzhujiemian::on_shipinfanghu_triggered()
{
    if (m_shipinWin == nullptr) {
        m_shipinWin = new zi_LHS_shipinfanghu(this);

        // 绑定窗口销毁信号
        connect(m_shipinWin, &zi_LHS_shipinfanghu::destroyed, this, [=]() {
            m_shipinWin = nullptr;
            });

        // 绑定返回按钮信号
        connect(m_shipinWin, &zi_LHS_shipinfanghu::fanhuiClicked, this, [=]() {
            m_shipinWin->hide();
            this->show();
            });

        // 设置登录账号
        m_shipinWin->setLoginAccount(m_loginAccount);

        // 如果健康信息窗口存在，设置其指针
        if (m_healthWin != nullptr) {
            m_shipinWin->setHealthInfoWindow(m_healthWin);
        }
    }

    m_shipinWin->show();
    this->show();
}

// 疾病查询菜单项触发
void LHSzhujiemian::on_jibingchaxun_triggered()
{
    // 避免重复创建窗口
    if (m_diseaseWin == nullptr) {
        m_diseaseWin = new zi_LHS_jibingchaxun(this);

        // 绑定窗口销毁信号
        connect(m_diseaseWin, &zi_LHS_jibingchaxun::destroyed, this, [=]() {
            m_diseaseWin = nullptr;
            });

        // 绑定返回按钮信号
        connect(m_diseaseWin, &zi_LHS_jibingchaxun::fanhuiClicked, this, [=]() {
            m_diseaseWin->hide();
            this->show();
            });
    }

    m_diseaseWin->show();
    this->show(); // 隐藏主界面，显示疾病查询窗口
}


void LHSzhujiemian::on_jinjihujiu_triggered()
{
    if (m_jinjiWin == nullptr) {
        m_jinjiWin = new zi_LHS_jinjihujiu(this);
        connect(m_jinjiWin, &zi_LHS_jinjihujiu::fanhuiClicked, this, [=]() {
            m_jinjiWin->hide();
            this->show();
            });
        connect(m_jinjiWin, &zi_LHS_jinjihujiu::destroyed, this, [=]() {
            m_jinjiWin = nullptr;
            });
        m_jinjiWin->setLoginAccount(m_loginAccount);
    }
    m_jinjiWin->show();
    this->show();
}

void LHSzhujiemian::on_huyanmoshi_triggered()
{
    if (m_huyan == nullptr) {
        m_huyan = new zi_LHS_huyanmoshi(this);
        connect(m_huyan, &zi_LHS_huyanmoshi::fanhuiClicked, this, [=]() {
            m_huyan->hide();
            this->show();
            });
        connect(m_huyan, &zi_LHS_huyanmoshi::destroyed, this, [=]() {
            m_huyan = nullptr;
            });
    }
    m_huyan->show();
    this->show(); 
}

void LHSzhujiemian::on_lastpb_clicked()
{
    QString pwd = ui.guanlimima->text().trimmed();
    if (pwd == "24304020127") {
        // 密码正确，隐藏主界面，创建管理员窗口
        if (m_adminWin == nullptr) {
            m_adminWin = new gl_LHS_shujuguanli();
            m_adminWin->setLoginAccount(m_loginAccount);  // 传递账号
            // 连接窗口关闭信号，以便返回登录
            connect(m_adminWin, &gl_LHS_shujuguanli::backToLogin, this, &LHSzhujiemian::onAdminWindowClosed);
            connect(m_adminWin, &gl_LHS_shujuguanli::destroyed, this, [=]() {
                m_adminWin = nullptr;
                });
        }
        this->hide();
        m_adminWin->show();
    }
    else {
        ui.wenzi->setText("密码错误，请重新输入！");
    }
}

void LHSzhujiemian::onAdminWindowClosed()
{
    // 关闭管理员窗口（如果存在）
    if (m_adminWin) {
        m_adminWin->close();
        m_adminWin->deleteLater();
        m_adminWin = nullptr;
    }
    // 返回登录界面
    emit backToLogin();
    this->close();  // 关闭主界面
}

// 全国疫情态势菜单项触发 - 打开网页链接
void LHSzhujiemian::on_quanguo_triggered()
{
    QDesktopServices::openUrl(QUrl("https://www.chinacdc.cn/jksj/jksj01/"));
}

// 疫情防控手册菜单项触发 - 打开本地PDF文件
void LHSzhujiemian::on_shouce_triggered()
{
    // 定义PDF文件路径（优先在应用程序目录下的Docs文件夹中查找）
    QString pdfPath = QCoreApplication::applicationDirPath() + "/Docs/疫情防控手册.pdf";

    // 如果Docs文件夹中不存在，则直接在应用程序目录中查找
    if (!QFile::exists(pdfPath)) {
        pdfPath = QCoreApplication::applicationDirPath() + "/疫情防控手册.pdf";
    }

    // 如果文件存在，则用系统默认程序打开
    if (QFile::exists(pdfPath)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(pdfPath));
    }
}

LHSzhujiemian::~LHSzhujiemian() {
    m_timer->stop();
    delete m_timer; // 显式释放计时器
    delete m_netMgr; // 释放网络管理器
    if (m_restWin != nullptr) {
        delete m_restWin;
        m_restWin = nullptr;
    }
    if (m_lifeWin != nullptr) {
        delete m_lifeWin;
        m_lifeWin = nullptr;
    }
    if (m_weatherWin != nullptr) { //释放天气窗口
        delete m_weatherWin;
        m_weatherWin = nullptr;
    }
    if (m_medicineWin != nullptr) {
        delete m_medicineWin;
        m_medicineWin = nullptr;
    }
    if (m_contactWin != nullptr) {//释放联系人窗口
        delete m_contactWin;
        m_contactWin = nullptr;
    }
    if (m_healthWin != nullptr) {//释放健康信息窗口
        delete m_healthWin;
        m_healthWin = nullptr;
    }
    if (m_shipinWin != nullptr) { // 释放食品防护窗口
        delete m_shipinWin;
        m_shipinWin = nullptr;
    }
    if (m_diseaseWin != nullptr) {// 释放疾病查询窗口
        delete m_diseaseWin;
        m_diseaseWin = nullptr;
    }
    if (m_jinjiWin != nullptr) {// 释放紧急呼救窗口
        delete m_jinjiWin;
        m_jinjiWin = nullptr;
    }
    if (m_huyan != nullptr) {// 释放护眼模式窗口
        delete m_huyan;
        m_huyan = nullptr;
    }
    if (m_adminWin != nullptr) {// 释放紧急呼救窗口
        delete m_adminWin;
        m_adminWin = nullptr;
    }
    /*if (m_manualWin != nullptr) { // 新增：释放疫情防控手册窗口
        delete m_manualWin;
        m_manualWin = nullptr;
    }*/
}
