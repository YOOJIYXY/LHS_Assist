#include "zi_LHS_jiankangxinxi.h"
#include <QDebug>
#include <QDate>

zi_LHS_jiankangxinxi::zi_LHS_jiankangxinxi(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    // 初始化血型选择框（在UI中已经设置）
    // 设置有无残疾选择框的默认值
    ui.canji->setItemText(0, "请选择");

    // 隐藏frame_2文本框
    ui.frame_2->hide();

    // 监听当前疾病变化
    connect(ui.dangqian, &QTextEdit::textChanged, this, &zi_LHS_jiankangxinxi::on_dangqian_textChanged);
}

zi_LHS_jiankangxinxi::~zi_LHS_jiankangxinxi()
{}

// 验证账号是否存在于数据库
bool zi_LHS_jiankangxinxi::validateAccount(const QString& account) {
    QVariantMap userInfo = DbHelper::getUserInfo(account);
    return !userInfo.isEmpty();
}

// 获取当前日期
QString zi_LHS_jiankangxinxi::getCurrentDate() {
    return QDate::currentDate().toString("yyyy/MM/dd");
}

// 设置登录账号并初始化健康信息文件
void zi_LHS_jiankangxinxi::setLoginAccount(const QString& account) {
    // 验证账号是否存在于数据库
    if (!validateAccount(account)) {
        QMessageBox::critical(this, "错误", QString("账号【%1】不存在于数据库，无法创建健康信息文件！").arg(account));
        return;
    }

    m_loginAccount = account;

    // 创建Jiankangxinxi子目录（不存在则创建）
    QDir healthDir(QCoreApplication::applicationDirPath() + "/Jiankangxinxi");
    if (!healthDir.exists()) {
        healthDir.mkdir(".");
    }

    // 文件路径：Jiankangxinxi/账号_jiankangxinxi.txt
    m_txtFilePath = healthDir.absolutePath() + "/" + account + "_jiankangxinxi.txt";

    // 初始化健康信息文件
    initHealthFile();

    // 加载健康信息
    loadHealthInfo();
}

// 初始化健康信息文件（不存在则创建）
void zi_LHS_jiankangxinxi::initHealthFile() {
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法创建健康信息文件！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.exists()) {
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            // 创建空的JSON结构
            QJsonObject jsonObj;
            jsonObj["xuexing"] = "";
            jsonObj["canji"] = "";
            jsonObj["guominfood"] = "";
            jsonObj["guominyao"] = "";
            jsonObj["wangqibing"] = "";
            jsonObj["shoushujilu"] = "";
            jsonObj["waishangjilu"] = "";
            jsonObj["shuxuejilu"] = "";
            jsonObj["yichuanbing"] = "";
            jsonObj["dangqian"] = ""; // 确保有当前疾病字段

            QJsonDocument doc(jsonObj);
            QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            out.setEncoding(QStringConverter::Utf8);
#endif
            out << doc.toJson();
            file.close();
            qDebug() << "健康信息文件创建成功：" << m_txtFilePath;
            qDebug() << "初始JSON内容：" << doc.toJson();
        }
        else {
            QMessageBox::critical(this, "错误", QString("创建健康信息文件失败：%1").arg(file.errorString()));
        }
    }
}

// 加载健康信息到UI
void zi_LHS_jiankangxinxi::loadHealthInfo() {
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        qDebug() << "健康信息文件不存在或路径为空";
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取健康信息文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QString jsonStr = in.readAll();
    file.close();

    qDebug() << "从文件读取的健康信息JSON：" << jsonStr;

    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (doc.isNull()) {
        QMessageBox::warning(this, "警告", "健康信息文件格式错误，将使用默认值");
        return;
    }

    m_healthData = doc.object();

    // 调试输出所有字段
    qDebug() << "血型字段：" << m_healthData["xuexing"].toString();
    qDebug() << "当前疾病字段：" << m_healthData["dangqian"].toString();
    qDebug() << "JSON所有键：" << m_healthData.keys();

    // 加载到UI
    ui.xuexing->setCurrentText(m_healthData["xuexing"].toString());
    ui.canji->setCurrentText(m_healthData["canji"].toString());
    ui.guominfood->setPlainText(m_healthData["guominfood"].toString());
    ui.guominyao->setPlainText(m_healthData["guominyao"].toString());
    ui.wangqibing->setPlainText(m_healthData["wangqibing"].toString());
    ui.shoushujilu->setPlainText(m_healthData["shoushujilu"].toString());
    ui.waishangjilu->setPlainText(m_healthData["waishangjilu"].toString());
    ui.shuxuejilu->setPlainText(m_healthData["shuxuejilu"].toString());
    ui.yichuanbing->setPlainText(m_healthData["yichuanbing"].toString());

    // 重要修改：始终从文件加载当前疾病并显示
    QString dangqianFromFile = m_healthData["dangqian"].toString();
    ui.dangqian->setPlainText(dangqianFromFile);
    qDebug() << "当前疾病从文件加载：" << dangqianFromFile;

    // 保存原始当前疾病内容
    m_originalDangqian = dangqianFromFile;

    // 更新病史记录显示
    updateBingdejilu();
}

// 保存健康信息到文件
// 保存健康信息到文件
void zi_LHS_jiankangxinxi::saveHealthInfo() {
    if (m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "健康信息文件路径无效，无法保存！");
        return;
    }

    // 获取当前疾病内容
    QString currentDangqian = ui.dangqian->toPlainText().trimmed();

    // 重要修改：不再自动将当前疾病移动到既往病史
    // 只有当用户主动清空当前疾病时，才会将之前的当前疾病添加到既往病史

    // 更新健康数据对象
    m_healthData["xuexing"] = ui.xuexing->currentText();
    m_healthData["canji"] = ui.canji->currentText();
    m_healthData["guominfood"] = ui.guominfood->toPlainText();
    m_healthData["guominyao"] = ui.guominyao->toPlainText();
    m_healthData["wangqibing"] = ui.wangqibing->toPlainText();
    m_healthData["shoushujilu"] = ui.shoushujilu->toPlainText();
    m_healthData["waishangjilu"] = ui.waishangjilu->toPlainText();
    m_healthData["shuxuejilu"] = ui.shuxuejilu->toPlainText();
    m_healthData["yichuanbing"] = ui.yichuanbing->toPlainText();
    m_healthData["dangqian"] = currentDangqian; // 直接保存当前疾病到文件

    // 保存到文件
    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::critical(this, "错误", QString("保存健康信息失败：%1").arg(file.errorString()));
        return;
    }

    QJsonDocument doc(m_healthData);
    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#endif
    out << doc.toJson();
    file.close();

    // 更新原始当前疾病
    m_originalDangqian = currentDangqian;

    // 更新病史记录显示
    updateBingdejilu();

    qDebug() << "健康信息保存成功：" << m_txtFilePath;
    qDebug() << "当前疾病已保存到文件：" << currentDangqian;
}

// 更新病史记录显示
void zi_LHS_jiankangxinxi::updateBingdejilu() {
    QString wangqibing = ui.wangqibing->toPlainText().trimmed();
    QString dangqian = ui.dangqian->toPlainText().trimmed();

    QString displayText;

    if (!wangqibing.isEmpty()) {
        displayText += "既往疾病————\n";
        displayText += wangqibing + "\n\n";
    }
    else {
        displayText += "既往疾病————\n（无）\n\n";
    }

    if (!dangqian.isEmpty()) {
        displayText += "当前疾病————\n";
        displayText += dangqian;
    }
    else {
        displayText += "当前疾病————\n（无）";
    }

    ui.bingdejilu->setPlainText(displayText);

    qDebug() << "更新病史记录显示：";
    qDebug() << "既往病史：" << wangqibing;
    qDebug() << "当前疾病：" << dangqian;
}

// 清空所有输入字段
void zi_LHS_jiankangxinxi::clearAllFields() {
    ui.xuexing->setCurrentIndex(0); // 设置为"选择血型"
    ui.canji->setCurrentIndex(0);   // 设置为"请选择"
    ui.guominfood->clear();
    ui.guominyao->clear();
    ui.wangqibing->clear();
    ui.shoushujilu->clear();
    ui.waishangjilu->clear();
    ui.shuxuejilu->clear();
    ui.yichuanbing->clear();
    ui.dangqian->clear();

    // 更新原始当前疾病
    m_originalDangqian = "";

    // 更新病史记录显示
    updateBingdejilu();
}

// 检查当前疾病是否被修改
bool zi_LHS_jiankangxinxi::isDangqianModified() {
    QString currentDangqian = ui.dangqian->toPlainText().trimmed();
    return (currentDangqian != m_originalDangqian);
}

// 获取原始的当前疾病
QString zi_LHS_jiankangxinxi::getOriginalDangqian() {
    return m_originalDangqian;
}

// 返回按钮槽函数
void zi_LHS_jiankangxinxi::on_tuichu_clicked() {
    // 隐藏frame_2（如果显示）
    if (ui.frame_2->isVisible()) {
        ui.frame_2->hide();
    }

    emit tuichuClicked();
    this->hide();
}

// 取消修改按钮槽函数
void zi_LHS_jiankangxinxi::on_quxiaoxiugai_clicked() {
    // 重新加载健康信息（恢复为文件中的原始数据）
    loadHealthInfo();
    QMessageBox::information(this, "提示", "已取消修改，恢复为原始健康信息！");
}

// 清空按钮槽函数
void zi_LHS_jiankangxinxi::on_shanchusuoyou_clicked() {
    int ret = QMessageBox::question(this, "确认清空",
        "确定要清空所有健康信息吗？此操作不可撤销！",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        clearAllFields();
        QMessageBox::information(this, "成功", "所有健康信息已清空！");
    }
}

// 确认修改按钮槽函数
void zi_LHS_jiankangxinxi::on_querenxiugai_clicked() {
    // 先保存健康信息
    saveHealthInfo();

    // 获取当前疾病内容
    QString currentDangqian = ui.dangqian->toPlainText().trimmed();

    // 询问用户是否要将当前疾病添加到既往病史
    if (!currentDangqian.isEmpty()) {
        int ret = QMessageBox::question(this, "添加到既往病史",
            "是否将当前疾病添加到既往病史？\n\n当前疾病：" + currentDangqian,
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

        if (ret == QMessageBox::Yes) {
            QString wangqibing = ui.wangqibing->toPlainText().trimmed();
            QString dateStr = getCurrentDate();

            // 添加到既往病史中
            if (!wangqibing.isEmpty()) {
                wangqibing += "\n";
            }
            wangqibing += QString("%1: %2").arg(dateStr).arg(currentDangqian);
            ui.wangqibing->setPlainText(wangqibing);

            // 清空当前疾病
            ui.dangqian->clear();

            // 再次保存（包括清空的当前疾病和更新后的既往病史）
            saveHealthInfo();

            QMessageBox::information(this, "成功",
                "当前疾病已添加到既往病史，并已清空当前疾病字段！");
        }
        else {
            QMessageBox::information(this, "成功", "健康信息修改保存成功！");
        }
    }
    else {
        QMessageBox::information(this, "成功", "健康信息修改保存成功！");
    }
}

// 查看文件按钮槽函数
void zi_LHS_jiankangxinxi::on_chakan_clicked() {
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "健康信息文件不存在！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取健康信息文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QString jsonStr = in.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (doc.isNull()) {
        QMessageBox::warning(this, "警告", "健康信息文件格式错误！");
        return;
    }

    QJsonObject jsonObj = doc.object();

    // 格式化显示JSON内容
    QString formattedText;
    formattedText += "===== 健康信息文件内容 =====\n\n";
    formattedText += QString("血型: %1\n").arg(jsonObj["xuexing"].toString());
    formattedText += QString("有无残疾: %1\n").arg(jsonObj["canji"].toString());
    formattedText += QString("过敏食物: %1\n").arg(jsonObj["guominfood"].toString());
    formattedText += QString("过敏药物: %1\n").arg(jsonObj["guominyao"].toString());
    formattedText += QString("既往病史: %1\n").arg(jsonObj["wangqibing"].toString().replace("\n", "\\n"));
    formattedText += QString("手术记录: %1\n").arg(jsonObj["shoushujilu"].toString());
    formattedText += QString("外伤记录: %1\n").arg(jsonObj["waishangjilu"].toString());
    formattedText += QString("输血记录: %1\n").arg(jsonObj["shuxuejilu"].toString());
    formattedText += QString("遗传病史: %1\n").arg(jsonObj["yichuanbing"].toString());
    formattedText += QString("当前疾病: %1\n").arg(jsonObj["dangqian"].toString());

    // 显示quanbu文本框并设置内容
    ui.quanbu->setPlainText(formattedText);
    ui.frame_2->show();
}

// 当前疾病变化监听
void zi_LHS_jiankangxinxi::on_dangqian_textChanged() {
    // 更新病史记录显示
    updateBingdejilu();
}