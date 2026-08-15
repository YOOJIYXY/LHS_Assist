#include "zi_LHS_yaopinfanghu.h"
#include <QDebug>
#include <QRegularExpression>

zi_LHS_yaopinfanghu::zi_LHS_yaopinfanghu(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    // 初始化日期控件为当前日期
    ui.dateyao->setDate(QDate::currentDate());

    // 绑定按钮信号槽（如果UI设计师未自动绑定）
    /*connect(ui.tuichu, &QPushButton::clicked, this, &zi_LHS_yaopinfanghu::on_tuichu_clicked);
    connect(ui.addyao, &QPushButton::clicked, this, &zi_LHS_yaopinfanghu::on_addyao_clicked);
    connect(ui.shanchusuoyou, &QPushButton::clicked, this, &zi_LHS_yaopinfanghu::on_shanchusuoyou_clicked);*/
}

zi_LHS_yaopinfanghu::~zi_LHS_yaopinfanghu()
{}

// 验证账号是否存在于数据库
bool zi_LHS_yaopinfanghu::validateAccount(const QString& account) {
    QVariantMap userInfo = DbHelper::getUserInfo(account);
    return !userInfo.isEmpty();
}

// 设置登录账号，初始化TXT文件路径
void zi_LHS_yaopinfanghu::setLoginAccount(const QString& account) {
    // 验证账号有效性
    if (!validateAccount(account)) {
        QMessageBox::critical(this, "错误", QString("账号【%1】不存在于数据库，无法创建药品文件！").arg(account));
        return;
    }

    // 创建Medicine目录（不存在则创建）
    m_loginAccount = account;
    QDir medicineDir(QCoreApplication::applicationDirPath() + "/Medicine");
    if (!medicineDir.exists()) {
        medicineDir.mkdir(".");
    }

    // TXT文件路径：Medicine/账号_Medicine.txt
    m_txtFilePath = medicineDir.absolutePath() + "/" + account + "_Medicine.txt";

    // 初始化TXT文件
    initTxtFile();

    // 加载所有药品并分类显示
    loadAllMedicine();
    classifyMedicine();
}

// 初始化TXT文件（不存在则创建）
void zi_LHS_yaopinfanghu::initTxtFile() {
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法创建药品文件！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.exists()) {
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.close();
            QMessageBox::information(this, "提示", QString("为账号【%1】创建药品文件成功：%2").arg(m_loginAccount).arg(m_txtFilePath));
        }
        else {
            QMessageBox::critical(this, "错误", QString("创建药品文件失败：%1").arg(file.errorString()));
        }
    }
}

// 加载所有药品到cangkuyaopin
void zi_LHS_yaopinfanghu::loadAllMedicine() {
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        ui.cangkuyaopin->clear();
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取药品文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QString allContent = in.readAll();
    ui.cangkuyaopin->setPlainText(allContent);
    file.close();
}

// 保存内容到TXT文件
bool zi_LHS_yaopinfanghu::saveContentToTxt(const QString& content) {
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "药品文件不存在，无法保存内容！");
        return false;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::critical(this, "错误", QString("写入药品文件失败：%1").arg(file.errorString()));
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#endif
    out << content;
    file.close();
    return true;
}

// 计算剩余月数（购买日期 + 保质期月数 - 当前日期）
int zi_LHS_yaopinfanghu::calculateRemainingMonths(const QDate& buyDate, int shelfLife) {
    QDate expireDate = buyDate.addMonths(shelfLife); // 过期日期
    QDate currentDate = QDate::currentDate();

    // 计算年差和月差
    int years = expireDate.year() - currentDate.year();
    int months = expireDate.month() - currentDate.month();
    int totalMonths = years * 12 + months;

    // 调整：如果日期未到，月数减1（仅精确到月）
    if (expireDate.day() < currentDate.day()) {
        totalMonths--;
    }

    return totalMonths;
}

// 生成药品行（格式：布洛芬缓释胶囊 - 购买日期：2026年1月5日 - 保质期：12月 - 状态：正常（剩余10个月））
QString zi_LHS_yaopinfanghu::generateMedicineLine(const QString& name, const QDate& buyDate, int shelfLife) {
    // 计算剩余月数和状态
    int remainingMonths = calculateRemainingMonths(buyDate, shelfLife);
    QString status;
    QString statusDesc;

    if (remainingMonths < 0) {
        status = "已过期";
        statusDesc = QString("已过期（超期%1个月）").arg(-remainingMonths);
    }
    else if (remainingMonths < 1) {
        status = "即将过期";
        statusDesc = "即将过期（剩余不足1个月）";
    }
    else {
        status = "正常";
        statusDesc = QString("正常（剩余%1个月）").arg(remainingMonths);
    }

    // 拼接格式
    return QString("%1 - 购买日期：%2 - 保质期：%3月 - 状态：%4")
        .arg(name)
        .arg(buyDate.toString("yyyy年M月d日"))
        .arg(shelfLife)
        .arg(statusDesc);
}

// 分类显示药品
void zi_LHS_yaopinfanghu::classifyMedicine() {
    QString allContent = ui.cangkuyaopin->toPlainText();
    QStringList lines = allContent.split("\n", Qt::SkipEmptyParts);

    QString linqiContent;   // 即将过期
    QString guoqiContent;   // 已过期

    // 正则匹配状态
    QRegularExpression regExp(R"(状态：([^（]+)（.*）)");

    for (const QString& line : lines) {
        QRegularExpressionMatch match = regExp.match(line);
        if (match.hasMatch()) {
            QString status = match.captured(1);
            if (status == "即将过期") {
                linqiContent += line + "\n";
            }
            else if (status == "已过期") {
                guoqiContent += line + "\n";
            }
        }
    }

    // 显示分类内容
    ui.cangkulinqi->setPlainText(linqiContent.trimmed());
    ui.cangkuguoqi->setPlainText(guoqiContent.trimmed());
}

// 返回按钮槽函数（返回主界面）
void zi_LHS_yaopinfanghu::on_tuichu_clicked() {
    emit fanhuiClicked();
    this->hide();
}

// 添加药品按钮槽函数
void zi_LHS_yaopinfanghu::on_addyao_clicked() {
    // 前置校验
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法添加药品！");
        return;
    }

    // 获取输入内容
    QString name = ui.nameyao->text().trimmed();
    QDate buyDate = ui.dateyao->date();
    int shelfLife = ui.overyao->value(); // 保质期（月）

    // 校验输入
    if (name.isEmpty()) {
        QMessageBox::warning(this, "提示", "药品名称不能为空！");
        return;
    }
    if (shelfLife <= 0) {
        QMessageBox::warning(this, "提示", "保质期必须大于0个月！");
        return;
    }

    // 生成药品行
    QString newLine = generateMedicineLine(name, buyDate, shelfLife);

    // 追加到文件
    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadWrite | QIODevice::Text | QIODevice::Append)) {
        QMessageBox::critical(this, "错误", QString("添加药品失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#endif
    out << newLine << "\n";
    file.close();

    // 刷新显示
    loadAllMedicine();
    classifyMedicine();

    // 清空输入框
    ui.nameyao->clear();
    ui.dateyao->setDate(QDate::currentDate());
    ui.overyao->setValue(12); // 重置为默认12个月

    QMessageBox::information(this, "成功", "药品添加成功！");
}

// 删除所有过期药品槽函数
void zi_LHS_yaopinfanghu::on_shanchusuoyou_clicked() {
    // 确认删除
    int ret = QMessageBox::question(this, "确认删除", "是否确认删除所有已过期的药品？",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    // 读取所有内容，过滤掉已过期的行
    QString allContent = ui.cangkuyaopin->toPlainText();
    QStringList lines = allContent.split("\n", Qt::SkipEmptyParts);
    QString newContent;

    QRegularExpression regExp(R"(状态：已过期（.*）)");
    for (const QString& line : lines) {
        if (!regExp.match(line).hasMatch()) {
            newContent += line + "\n";
        }
    }

    // 保存到文件
    if (saveContentToTxt(newContent.trimmed())) {
        // 刷新显示
        loadAllMedicine();
        classifyMedicine();
        QMessageBox::information(this, "成功", "已删除所有过期药品！");
    }
}