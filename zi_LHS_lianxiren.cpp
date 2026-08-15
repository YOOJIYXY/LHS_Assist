#include "zi_LHS_lianxiren.h"
#include <QDebug>

zi_LHS_lianxiren::zi_LHS_lianxiren(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);
}

zi_LHS_lianxiren::~zi_LHS_lianxiren()
{}

// 验证账号是否存在于数据库
bool zi_LHS_lianxiren::validateAccount(const QString& account) {
    QVariantMap userInfo = DbHelper::getUserInfo(account);
    return !userInfo.isEmpty(); // 数据库中存在该账号则返回true
}

// 设置登录账号并初始化联系人文件
void zi_LHS_lianxiren::setLoginAccount(const QString& account) {
    // 第一步：验证账号是否存在于数据库
    if (!validateAccount(account)) {
        QMessageBox::critical(this, "错误", QString("账号【%1】不存在于数据库，无法创建联系人文件！").arg(account));
        return;
    }

    // 第二步：确认账号有效，设置TXT文件路径
    m_loginAccount = account;

    // 创建Lianxiren子目录（不存在则创建）
    QDir contactDir(QCoreApplication::applicationDirPath() + "/Lianxiren");
    if (!contactDir.exists()) {
        contactDir.mkdir(".");
    }

    // 联系人文件路径：Lianxiren/账号_lianxiren.txt
    m_txtFilePath = contactDir.absolutePath() + "/" + account + "_lianxiren.txt";

    // 第三步：初始化联系人文件
    initContactFile();

    // 第四步：加载所有联系人到电话簿
    loadAllContacts();
}

// 初始化联系人文件（不存在则创建）
void zi_LHS_lianxiren::initContactFile() {
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法创建联系人文件！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.exists()) {
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.close();
            qDebug() << "联系人文件创建成功：" << m_txtFilePath;
        }
        else {
            QMessageBox::critical(this, "错误", QString("创建联系人文件失败：%1").arg(file.errorString()));
        }
    }
}

// 加载所有联系人到dianhuabu部件
void zi_LHS_lianxiren::loadAllContacts() {
    // 如果还没有设置文件路径，直接返回
    if (m_txtFilePath.isEmpty()) {
        ui.dianhuabu->clear();
        return;
    }

    if (!QFile::exists(m_txtFilePath)) {
        ui.dianhuabu->clear();
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取联系人文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QString allContent = in.readAll();
    ui.dianhuabu->setPlainText(allContent);
    file.close();
}

// 保存联系人到文件
bool zi_LHS_lianxiren::saveContactsToFile(const QString& content) {
    if (m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "联系人文件路径无效，无法保存！");
        return false;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::critical(this, "错误", QString("保存联系人文件失败：%1").arg(file.errorString()));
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

// 添加联系人到文件（追加模式）
void zi_LHS_lianxiren::addContactToFile(const QString& contactInfo) {
    if (m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "联系人文件路径无效，无法添加！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        QMessageBox::critical(this, "错误", QString("添加联系人失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#endif
    out << contactInfo << "\n";
    file.close();
}

// 从文件中删除单个指定联系人
void zi_LHS_lianxiren::deleteContactFromFile(const QString& contactToDelete) {
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "联系人文件不存在，无法删除！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取联系人文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QStringList contacts;

    // 读取所有联系人
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty() && line != contactToDelete) {
            contacts.append(line);
        }
    }
    file.close();

    // 重新写入文件
    if (!saveContactsToFile(contacts.join("\n"))) {
        QMessageBox::critical(this, "错误", "删除联系人失败！");
    }
}

// 删除选中的多个联系人
void zi_LHS_lianxiren::deleteSelectedContacts() {
    // 获取charen中显示的查询结果
    QString charenContent = ui.charen->toPlainText().trimmed();

    if (charenContent.isEmpty() ||
        charenContent == "未找到匹配的联系人" ||
        charenContent == "联系人文件不存在" ||
        charenContent == "没有信息") {
        QMessageBox::warning(this, "提示", "没有可删除的联系人！");
        return;
    }

    // 确认删除
    int ret = QMessageBox::question(this, "确认删除",
        "确定要删除选中的联系人吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (ret != QMessageBox::Yes) {
        return;
    }

    // 按行分割联系人
    QStringList contactsToDelete = charenContent.split("\n", Qt::SkipEmptyParts);

    if (contactsToDelete.isEmpty()) {
        QMessageBox::warning(this, "提示", "没有有效的联系人可删除！");
        return;
    }

    // 读取当前文件中的所有联系人
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "联系人文件不存在！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取联系人文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QStringList allContacts;

    // 读取所有联系人
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty() && !contactsToDelete.contains(line)) {
            // 只保留不在删除列表中的联系人
            allContacts.append(line);
        }
    }
    file.close();

    // 保存更新后的联系人列表
    if (saveContactsToFile(allContacts.join("\n"))) {
        // 刷新电话簿显示
        loadAllContacts();

        // 清空查询结果显示
        ui.charen->clear();
        ui.charen->setPlainText("没有信息");

        // 清空关键字输入框
        ui.guanjianzi->clear();

        QMessageBox::information(this, "成功", QString("成功删除了 %1 个联系人！").arg(contactsToDelete.size()));
    }
    else {
        QMessageBox::critical(this, "错误", "删除联系人失败！");
    }
}

// 退出按钮槽函数
void zi_LHS_lianxiren::on_tuichu_clicked() {
    emit tuichuClicked();
    this->hide();
}

// 添加联系人按钮槽函数
void zi_LHS_lianxiren::on_addren_clicked() {
    // 前置校验：账号和文件路径有效
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法添加联系人！");
        return;
    }

    // 获取输入内容
    QString name = ui.ppnamer->text().trimmed();
    QString number = ui.number->text().trimmed();
    QString danwei = ui.danwei->text().trimmed();

    // 校验输入
    if (name.isEmpty() || number.isEmpty()) {
        QMessageBox::warning(this, "提示", "联系人和电话不能为空！");
        return;
    }

    // 格式化联系人信息：姓名--电话--单位
    QString contactInfo = QString("%1--%2--%3").arg(name).arg(number).arg(danwei.isEmpty() ? "未填写单位" : danwei);

    // 添加到文件
    addContactToFile(contactInfo);

    // 刷新电话簿显示
    loadAllContacts();

    // 清空输入框
    ui.ppnamer->clear();
    ui.number->clear();
    ui.danwei->clear();

    QMessageBox::information(this, "成功", "联系人添加成功！");
}

// 查询按钮槽函数
void zi_LHS_lianxiren::on_chaxun_clicked() {
    QString keyword = ui.guanjianzi->text().trimmed();

    if (keyword.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入关键字进行查询！");
        return;
    }

    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        ui.charen->setPlainText("联系人文件不存在");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取联系人文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QStringList foundContacts;

    // 逐行查找包含关键字的联系人
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.contains(keyword, Qt::CaseInsensitive)) {
            foundContacts.append(line);
        }
    }
    file.close();

    // 显示查询结果
    if (!foundContacts.isEmpty()) {
        ui.charen->setPlainText(foundContacts.join("\n"));
    }
    else {
        ui.charen->setPlainText("未找到匹配的联系人");
    }
}

// 新增：删除按钮槽函数
void zi_LHS_lianxiren::on_shanchu_clicked() {
    deleteSelectedContacts();
}