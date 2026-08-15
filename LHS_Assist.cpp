#include "LHS_Assist.h"
#include "ui_LHS_Assist.h"
#include "Zhuce.h"
#include "DbHelper.h"  // 引入数据库工具类
#include <QMessageBox>
#include "LHSzhujiemian.h" // 包含主界面头文件
#include <QMessageBox>
#include "GlobalHotkeyFilter.h" 

LHS_Assist::LHS_Assist(QWidget* parent) : QMainWindow(parent), ui(new Ui::LHS_AssistClass) {
    ui->setupUi(this);
    //page00 = new Zhuce(this);
    page00 = new Zhuce();
    // 绑定信号槽
    connect(ui->PBtoZhuce, &QPushButton::clicked, this, [=]() {
        this->hide();
        page00->show();
        });
    connect(page00, &Zhuce::back, this, [=]() {
        page00->hide();
        this->show();
        });
    connect(ui->denglu, &QPushButton::clicked, this, &LHS_Assist::onLoginClicked);

    // 预检查数据库连接
    DbHelper::getDbConnection();
}

// 登录按钮点击（核心：查询数据库）
void LHS_Assist::onLoginClicked() {
    // 1. 校验协议勾选
    if (!ui->tongyi->isChecked()) {
        ui->tishi->setText("请勾选同意协议！");
        ui->tishi->setStyleSheet("color: red;");
        return;
    }

    // 2. 获取账号密码（字段名是zhanghu！）
    QString zhanghu = ui->zhanghao->text().trimmed();
    QString mima = ui->mimadenglu->text().trimmed();

    // 3. 空值校验
    if (zhanghu.isEmpty() || mima.isEmpty()) {
        ui->tishi->setText("请输入您的帐户和密码！");
        ui->tishi->setStyleSheet("color: red;");
        return;
    }

    /* 4. 登录校验 + 跳转主界面
    if (DbHelper::checkUserLogin(zhanghu, mima)) {
        ui->mimadenglu->clear();
        this->hide(); // 隐藏登录窗口
        LHSzhujiemian* mainWin = new LHSzhujiemian(this);
        mainWin->setLoginAccount(zhanghu); // 传递登录账号
        mainWin->show(); // 显示主界面
    }
    else {
        ui->tishi->setText("Wrong account or password!");
        ui->tishi->setStyleSheet("color: red;");
        ui->mimadenglu->clear();
    }*/
    if (DbHelper::checkUserLogin(zhanghu, mima)) {
        ui->mimadenglu->clear();
        ui->tishi->clear(); // 清空错误提示

        // 先销毁旧的主界面（防止多实例）
        static LHSzhujiemian* mainWin = nullptr;
        if (mainWin != nullptr) {
            delete mainWin;
            mainWin = nullptr;
        }

        mainWin = new LHSzhujiemian(); // 不要设置父对象！否则登录界面隐藏会导致主界面也隐藏
        mainWin->setLoginAccount(zhanghu);

        // 监听返回登录信号（核心：主界面关闭后显示登录界面）
        connect(mainWin, &LHSzhujiemian::backToLogin, this, [=]() {
            this->show(); // 显示登录界面
            ui->zhanghao->clear(); // 清空账号
            ui->tongyi->setChecked(false); // 取消协议勾选
            });

        // 监听主界面关闭信号（防止进程残留）
        connect(mainWin, &LHSzhujiemian::destroyed, this, [=]() {
            mainWin = nullptr; // 清空指针
            });

        // 连接全局热键信号到主窗口的槽函数 
        connect(GlobalHotkeyFilter::instance(), &GlobalHotkeyFilter::emergencyHotkeyPressed,
            mainWin, &LHSzhujiemian::onGlobalHotkeyTriggered);
        // 初始化时加载用户设置的快捷键
        //GlobalHotkeyFilter::instance()->setHotKe;//(从文件读取的快捷键)

        this->hide();
        mainWin->show();
    }
    else {
        ui->tishi->setText("错误的帐户或密码！");
        ui->tishi->setStyleSheet("color: red;");
        ui->mimadenglu->clear();
    }
}

LHS_Assist::~LHS_Assist() {
    delete page00;
    delete ui;
}
