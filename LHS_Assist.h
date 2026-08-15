#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_LHS_Assist.h"
#include "Zhuce.h"//注册界面类

namespace Ui {
    class LHS_AssistClass;
}

class LHS_Assist : public QMainWindow
{
    Q_OBJECT

public:
     LHS_Assist(QWidget *parent = 0);
    ~LHS_Assist();
    class Zhuce* page00 = NULL;//这个page00指针用来保存注册界面实例化地址
    //Zhuce* page00;
private:
    Ui::LHS_AssistClass *ui;

private slots:
    void onLoginClicked();
};