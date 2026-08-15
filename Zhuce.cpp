#include "Zhuce.h"
#include "ui_Zhuce.h"
#include "DbHelper.h"  // 引入数据库工具类
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

Zhuce::Zhuce(QWidget* parent) : QMainWindow(parent), ui(new Ui::ZhuceClass) {
    ui->setupUi(this);

    // 1. 账号输入框配置（11位数字）
    ui->zhanghao->setPlaceholderText("请输入 11 位数字");
    QRegularExpression numRegExp("^[0-9]{0,11}$"); // 限制最多11位数字
    ui->zhanghao->setValidator(new QRegularExpressionValidator(numRegExp, this));

    // 2. 绑定信号槽
    connect(ui->zhanghao, &QLineEdit::textChanged, this, &Zhuce::onZhangHaoTextChanged);
    connect(ui->mima, &QLineEdit::textChanged, this, &Zhuce::onMimaTextChanged);
    connect(ui->suremima, &QLineEdit::textChanged, this, &Zhuce::onSureMimaTextChanged);
    connect(ui->PBsureAndDenglu, &QPushButton::clicked, this, &Zhuce::onPBsureAndDengluClicked);
    connect(ui->PBtoDenglu, &QPushButton::clicked, this, [=]() {
        emit back();
        this->hide();
        });

    // 初始化提示
    ui->tishiwenben->clear();
    // 预检查数据库连接
    DbHelper::getDbConnection();
}

Zhuce::~Zhuce() {
    delete ui;
}

// 注册按钮点击（核心：写入数据库）
void Zhuce::onPBsureAndDengluClicked() {
    QString zhanghu = ui->zhanghao->text().trimmed();  // 注意字段名是zhanghu！
    QString mima = ui->mima->text().trimmed();
    QString suremima = ui->suremima->text().trimmed();

    // 1. 空值校验
    if (zhanghu.isEmpty() || mima.isEmpty() || suremima.isEmpty()) {
        ui->tishiwenben->setText("请填写完整信息！");
        ui->tishiwenben->setStyleSheet("color: red;");
        return;
    }

    // 2. 规则校验
    if (!validateZhangHao(zhanghu) || !validateMima(mima) || !validateMimaMatch()) {
        return;
    }

    // 3. 写入数据库（核心修复：字段名改为zhanghu，增加主键重复处理）
    QVariantMap params;
    params[":zhanghu"] = zhanghu;
    params[":mima"] = mima;
    // ON DUPLICATE KEY UPDATE：避免重复注册报错
    QString sql = "INSERT INTO YonghuZhanghaoANDmima (zhanghu, mima) VALUES (:zhanghu, :mima) "
        "ON DUPLICATE KEY UPDATE mima = :mima";

    if (DbHelper::execSql(sql, params)) {
        QMessageBox::information(this, "成功", "注册成功！我们即将返回登录页面");
        ui->zhanghao->clear();
        ui->mima->clear();
        ui->suremima->clear();
        emit back();
        this->hide();
    }
    else {
        ui->tishiwenben->setText("注册失败！请检查数据库。");
        ui->tishiwenben->setStyleSheet("color: red;");
    }
}

// 以下校验函数保持不变（仅修正注释）
bool Zhuce::validateZhangHao(const QString& text) {
    if (text.length() != 11) {
        ui->tishiwenben->setText("帐户必须是 11 位数字长！");
        ui->tishiwenben->setStyleSheet("color: red;");
        setLineEditErrorStyle(ui->zhanghao);
        return false;
    }
    resetLineEditStyle(ui->zhanghao);
    ui->tishiwenben->clear();
    return true;
}

bool Zhuce::validateMima(const QString& text) {
    if (text.length() < 6 || text.length() > 16) {
        ui->tishiwenben->setText("密码长度必须为 6 到 16 个字符！");
        ui->tishiwenben->setStyleSheet("color: red;");
        setLineEditErrorStyle(ui->mima);
        return false;
    }
    resetLineEditStyle(ui->mima);
    ui->tishiwenben->clear();
    return true;
}

bool Zhuce::validateMimaMatch() {
    if (ui->mima->text() != ui->suremima->text()) {
        ui->tishiwenben->setText("两个密码不一致！");
        ui->tishiwenben->setStyleSheet("color: red;");
        setLineEditErrorStyle(ui->suremima);
        return false;
    }
    resetLineEditStyle(ui->suremima);
    ui->tishiwenben->clear();
    return true;
}

// 样式函数（不变）
void Zhuce::resetLineEditStyle(QLineEdit* lineEdit) {
    lineEdit->setStyleSheet("QLineEdit { border: 1px solid #ccc; }");
}

void Zhuce::setLineEditErrorStyle(QLineEdit* lineEdit) {
    lineEdit->setStyleSheet("QLineEdit { border: 1px solid red; color: red; }");
}

// 文本变化槽函数（不变）
void Zhuce::onZhangHaoTextChanged(const QString& text) { validateZhangHao(text); }
void Zhuce::onMimaTextChanged(const QString& text) { validateMima(text); }
void Zhuce::onSureMimaTextChanged(const QString& text) { validateMimaMatch(); }