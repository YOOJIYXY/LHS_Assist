#include "zi_LHS_shenghuoanpai.h"

zi_LHS_shenghuoanpai::zi_LHS_shenghuoanpai(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    // 绑定按钮信号槽
    /*connect(ui.fanhui, &QPushButton::clicked, this, &zi_LHS_shenghuoanpai::on_fanhui_clicked);
    connect(ui.tianjia, &QPushButton::clicked, this, &zi_LHS_shenghuoanpai::on_tianjia_clicked);
    connect(ui.chaxun, &QPushButton::clicked, this, &zi_LHS_shenghuoanpai::on_chaxun_clicked);
    connect(ui.surexiugai, &QPushButton::clicked, this, &zi_LHS_shenghuoanpai::on_surexiugai_clicked);
    connect(ui.noxiugai, &QPushButton::clicked, this, &zi_LHS_shenghuoanpai::on_noxiugai_clicked);*/

    // 初始化日期控件为当前日期
    ui.addriqi->setDate(QDate::currentDate());
    ui.xuanzeriqi->setDate(QDate::currentDate());
}

zi_LHS_shenghuoanpai::~zi_LHS_shenghuoanpai()
{}

// 验证账号是否存在于数据库（核心：关联DbHelper）
bool zi_LHS_shenghuoanpai::validateAccount(const QString& account) {
    // 调用DbHelper查询用户信息，非空则账号有效
    QVariantMap userInfo = DbHelper::getUserInfo(account);
    return !userInfo.isEmpty(); // 数据库中存在该账号则返回true
}

// 设置登录账号，初始化TXT文件路径（关联数据库验证）
void zi_LHS_shenghuoanpai::setLoginAccount(const QString& account) {
    // 第一步：验证账号是否存在于数据库
    if (!validateAccount(account)) {
        QMessageBox::critical(this, "错误", QString("账号【%1】不存在于数据库，无法创建安排文件！").arg(account));
        return;
    }

    // 第二步：确认账号有效，设置TXT文件路径（程序运行目录下的Anpai目录，避免文件混乱）
    m_loginAccount = account;
    // 创建Anpai子目录（不存在则创建）
    QDir anpaiDir(QCoreApplication::applicationDirPath() + "/Anpai");
    if (!anpaiDir.exists()) {
        anpaiDir.mkdir("."); // 创建当前目录
    }
    // TXT文件路径：Anpai/账号.txt（如 Anpai/13800138000.txt）
    m_txtFilePath = anpaiDir.absolutePath() + "/" + account + ".txt";

    // 第三步：初始化TXT文件（不存在则创建）
    initTxtFile();
    // 第四步：加载所有安排到suoyouanpai
    loadAllAnpai();
}

// 初始化TXT文件（不存在则创建空文件）
void zi_LHS_shenghuoanpai::initTxtFile() {
    // 双重校验：账号有效且路径已设置
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法创建TXT文件！");
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.exists()) {
        // 创建文件并关闭（仅创建空文件）
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.close();
            QMessageBox::information(this, "提示", QString("为账号【%1】创建安排文件成功：%2").arg(m_loginAccount).arg(m_txtFilePath));
        }
        else {
            QMessageBox::critical(this, "错误", QString("创建TXT文件失败：%1").arg(file.errorString()));
        }
    }
}

// 加载TXT中所有安排到suoyouanpai部件
void zi_LHS_shenghuoanpai::loadAllAnpai() {
    // 校验文件路径有效性
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "安排文件不存在，无法加载内容！");
        ui.suoyouanpai->clear();
        return;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取TXT文件失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
    //in.setCodec("UTF-8"); // 支持中文，和数据库编码保持一致
    QString allContent = in.readAll();
    ui.suoyouanpai->setPlainText(allContent); // 显示所有内容
    file.close();
}

// 保存内容到TXT文件（返回是否成功）
bool zi_LHS_shenghuoanpai::saveContentToTxt(const QString& content) {
    // 校验文件路径有效性
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "安排文件不存在，无法保存内容！");
        return false;
    }

    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::critical(this, "错误", QString("写入TXT文件失败：%1").arg(file.errorString()));
        return false;
    }

    QTextStream out(&file);
    //out.setCodec("UTF-8"); // 统一编码，避免中文乱码
    out << content;
    file.close();
    return true;
}

// 返回按钮槽函数
void zi_LHS_shenghuoanpai::on_fanhui_clicked() {
    emit fanhuiClicked();
    this->hide();
}

// 添加安排槽函数（日期+输入内容 写入TXT）
void zi_LHS_shenghuoanpai::on_tianjia_clicked() {
    // 前置校验：账号和文件路径有效
    if (m_loginAccount.isEmpty() || m_txtFilePath.isEmpty()) {
        QMessageBox::warning(this, "提示", "未设置有效账号，无法添加安排！");
        return;
    }

    // 获取输入内容和日期
    QString anpaiContent = ui.addanpai->toPlainText().trimmed();
    QDate addDate = ui.addriqi->date();
    QString dateStr = addDate.toString("yyyy/MM/dd");

    // 校验输入
    if (anpaiContent.isEmpty()) {
        QMessageBox::warning(this, "提示", "安排内容不能为空！");
        return;
    }

    // 拼接格式：日期+（输入的字）
    QString newLine = QString("%1（%2）").arg(dateStr).arg(anpaiContent);

    // 读取原有内容，追加新行
    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadWrite | QIODevice::Text | QIODevice::Append)) {
        QMessageBox::critical(this, "错误", QString("写入安排失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    //out.setCodec("UTF-8");
    out << newLine << "\n"; // 追加新行（换行分隔）
    file.close();

    // 刷新suoyouanpai显示
    loadAllAnpai();
    // 清空输入框
    ui.addanpai->clear();

    QMessageBox::information(this, "成功", "安排添加成功！");
    emit anpaiChanged(); // 新增：触发安排变更信号
}

// 查询安排槽函数（根据选择的日期查找对应行）
void zi_LHS_shenghuoanpai::on_chaxun_clicked() {
    // 前置校验：文件存在
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        ui.cxtext->setPlainText("这一天没有安排");
        QMessageBox::warning(this, "提示", "安排文件不存在，无法查询！");
        return;
    }

    // 获取查询日期
    QDate queryDate = ui.xuanzeriqi->date();
    QString queryDateStr = queryDate.toString("yyyy/MM/dd");

    // 读取TXT文件逐行查找
    QFile file(m_txtFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", QString("读取安排失败：%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
    //in.setCodec("UTF-8");
    QString targetLine;
    bool found = false;

    // 逐行匹配日期（格式：日期（内容））
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.startsWith(queryDateStr)) { // 行首是目标日期
            targetLine = line;
            found = true;
            break; // 只找第一条匹配的（如需全部匹配可取消break）
        }
    }
    file.close();

    // 显示结果
    if (found) {
        ui.cxtext->setPlainText(targetLine);
    }
    else {
        ui.cxtext->setPlainText("这一天没有安排");
    }
}

// 确认修改槽函数（将suoyouanpai的内容同步到TXT）
void zi_LHS_shenghuoanpai::on_surexiugai_clicked() {
    // 前置校验
    if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
        QMessageBox::warning(this, "提示", "安排文件不存在，无法保存修改！");
        return;
    }

    // 获取修改后的内容
    QString modifiedContent = ui.suoyouanpai->toPlainText().trimmed();
    // 保存到TXT
    if (saveContentToTxt(modifiedContent)) {
        QMessageBox::information(this, "成功", "安排内容修改并保存成功！");
        emit anpaiChanged(); // 新增：触发安排变更信号
    }
}

// 取消修改槽函数（刷新suoyouanpai为TXT原内容）
void zi_LHS_shenghuoanpai::on_noxiugai_clicked() {
    // 重新加载TXT原内容，覆盖当前编辑的内容
    loadAllAnpai();
    QMessageBox::information(this, "提示", "已取消修改，恢复为原内容！");
}