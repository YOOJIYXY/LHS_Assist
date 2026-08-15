#include "gl_LHS_shujuguanli.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QMessageBox>
#include <QDebug>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QStandardPaths>
#include "DbHelper.h"

gl_LHS_shujuguanli::gl_LHS_shujuguanli(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    ui.yichangxuanze->hide();
    ui.yichangopen->hide();

    connect(ui.mimachongzhi, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_mimachongzhi_clicked);
    connect(ui.shujugeshi, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_shujugeshi_clicked);
    connect(ui.shujubeifen, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_shujubeifen_clicked);
    connect(ui.yichangxiuzheng, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_yichangxiuzheng_clicked);
    connect(ui.yichangopen, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_yichangopen_clicked);
    connect(ui.zhenglishuchu, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_zhenglishuchu_clicked);
    connect(ui.biubiu, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_biubiu_clicked);
    connect(ui.chongdeng, &QPushButton::clicked, this, &gl_LHS_shujuguanli::on_chongdeng_clicked);
}

gl_LHS_shujuguanli::~gl_LHS_shujuguanli()
{
}

void gl_LHS_shujuguanli::setLoginAccount(const QString& account)
{
    m_loginAccount = account;
}

// 各个文件夹的文件路径
QString gl_LHS_shujuguanli::getAnpaiFilePath() {
    return QCoreApplication::applicationDirPath() + "/Anpai/" + m_loginAccount + ".txt";
}
QString gl_LHS_shujuguanli::getJiankangFilePath() {
    return QCoreApplication::applicationDirPath() + "/Jiankangxinxi/" + m_loginAccount + "_jiankangxinxi.txt";
}
QString gl_LHS_shujuguanli::getLianxirenFilePath() {
    return QCoreApplication::applicationDirPath() + "/Lianxiren/" + m_loginAccount + "_lianxiren.txt";
}
QString gl_LHS_shujuguanli::getMedicineFilePath() {
    return QCoreApplication::applicationDirPath() + "/Medicine/" + m_loginAccount + "_Medicine.txt";
}
QString gl_LHS_shujuguanli::getQiuzhuFilePath() {
    return QCoreApplication::applicationDirPath() + "/Qiuzhu/" + m_loginAccount + "_qiuzhu.txt";
}

// 获取该账号所有相关文件的完整路径列表（五个文件夹）
QStringList gl_LHS_shujuguanli::getAllAccountFiles()
{
    QStringList files;
    QString path;

    path = getAnpaiFilePath();
    if (QFile::exists(path)) files.append(path);

    path = getJiankangFilePath();
    if (QFile::exists(path)) files.append(path);

    path = getLianxirenFilePath();
    if (QFile::exists(path)) files.append(path);

    path = getMedicineFilePath();
    if (QFile::exists(path)) files.append(path);

    path = getQiuzhuFilePath();
    if (QFile::exists(path)) files.append(path);

    return files;
}

// 清空文件内容
void gl_LHS_shujuguanli::clearFileContent(const QString& filePath)
{
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.close();
    }
}

// 读取文件内容
QString gl_LHS_shujuguanli::readFileContent(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    in.setEncoding(QStringConverter::Utf8);
#endif
    QString content = in.readAll();
    file.close();
    return content;
}

// 写入文件内容
bool gl_LHS_shujuguanli::writeFileContent(const QString& filePath, const QString& content)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    out.setEncoding(QStringConverter::Utf8);
#endif
    out << content;
    file.close();
    return true;
}

// 获取桌面路径
QString gl_LHS_shujuguanli::getDesktopPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
}

// 2. mimachongzhi
void gl_LHS_shujuguanli::on_mimachongzhi_clicked()
{
    if (DbHelper::updatePassword(m_loginAccount, "1234567")) {
        QMessageBox::information(this, "成功", "密码已恢复默认设置（1234567）");
    }
    else {
        QMessageBox::critical(this, "失败", "密码重置失败，请检查数据库连接！");
    }
}

// 3. shujugeshi
void gl_LHS_shujuguanli::on_shujugeshi_clicked()
{
    int ret = QMessageBox::question(this, "确认", "确定要清空该账号所有相关文件的内容吗？此操作不可恢复！",
        QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) return;

    QStringList files = getAllAccountFiles();
    foreach(const QString & file, files) {
        clearFileContent(file);
    }
    QMessageBox::information(this, "完成", "所有文件内容已清空。");
}

// 4. shujubeifen
void gl_LHS_shujuguanli::on_shujubeifen_clicked()
{
    static bool isProcessing = false;
    if (isProcessing) return;
    isProcessing = true;

    QStringList files = getAllAccountFiles();
    if (files.isEmpty()) {
        QMessageBox::warning(this, "无文件", "该账号暂无任何数据文件。");
        isProcessing = false;
        return;
    }

    QString backupContent;
    foreach(const QString & file, files) {
        QFileInfo info(file);
        QString folderName = info.dir().dirName();
        backupContent += QString("===== %1 =====\n").arg(folderName);
        backupContent += readFileContent(file);
        backupContent += "\n\n";
    }

    QString desktopPath = getDesktopPath();
    QString backupFileName = desktopPath + "/" + m_loginAccount + "_beifen.txt";
    if (writeFileContent(backupFileName, backupContent)) {
        QMessageBox::information(this, "备份成功", QString("备份文件已保存至桌面：%1").arg(backupFileName));
    }
    else {
        QMessageBox::critical(this, "备份失败", "无法创建备份文件，请检查权限！");
    }

    isProcessing = false;
}

// 5. yichangxiuzheng
void gl_LHS_shujuguanli::on_yichangxiuzheng_clicked()
{
    QStringList files = getAllAccountFiles();
    if (files.isEmpty()) {
        QMessageBox::warning(this, "无文件", "该账号暂无任何数据文件。");
        return;
    }

    ui.yichangxuanze->clear();
    foreach(const QString & file, files) {
        QFileInfo info(file);
        QString display = info.dir().dirName() + "/" + info.fileName();
        ui.yichangxuanze->addItem(display, file);
    }
    ui.yichangxuanze->show();
    ui.yichangopen->show();
}

// 6. yichangopen
void gl_LHS_shujuguanli::on_yichangopen_clicked()
{
    int index = ui.yichangxuanze->currentIndex();
    if (index < 0) {
        QMessageBox::warning(this, "提示", "请先选择一个文件。");
        return;
    }
    QString filePath = ui.yichangxuanze->itemData(index).toString();
    QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
}

// 7. zhenglishuchu
void gl_LHS_shujuguanli::on_zhenglishuchu_clicked()
{
    QString jkPath = getJiankangFilePath();
    QString medPath = getMedicineFilePath();

    QString jkContent = readFileContent(jkPath);
    QString medContent = readFileContent(medPath);

    QString result = "=== 个人健康信息整理 ===\n\n";
    result += "【基础健康档案】\n";
    if (!jkContent.isEmpty()) {
        result += jkContent + "\n";
    }
    else {
        result += "（无记录）\n";
    }

    result += "\n【药品信息】\n";
    if (!medContent.isEmpty()) {
        result += medContent + "\n";
    }
    else {
        result += "（无记录）\n";
    }

    ui.yuchuli->setPlainText(result);
}

// 8. biubiu
void gl_LHS_shujuguanli::on_biubiu_clicked()
{
    static bool isProcessing = false;
    if (isProcessing) return;
    isProcessing = true;

    QString content = ui.yuchuli->toPlainText();
    if (content.isEmpty()) {
        QMessageBox::warning(this, "提示", "没有内容可保存，请先点击“数据整理输出”。");
        isProcessing = false;
        return;
    }

    QString desktopPath = getDesktopPath();
    QString dateTime = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString fileName = QString("%1_医疗信息整理_%2.txt").arg(m_loginAccount).arg(dateTime);
    QString fullPath = desktopPath + "/" + fileName;

    if (writeFileContent(fullPath, content)) {
        QMessageBox::information(this, "保存成功", QString("文件已保存至桌面：%1").arg(fullPath));
    }
    else {
        QMessageBox::critical(this, "保存失败", "无法创建文件，请检查权限！");
    }

    isProcessing = false;
}

// 10. chongdeng
void gl_LHS_shujuguanli::on_chongdeng_clicked()
{
    emit backToLogin();
    this->close();
}