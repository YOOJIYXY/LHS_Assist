#include "LHS_Assist.h"
#include "GlobalHotkeyFilter.h"
#include <QtWidgets/QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // 安装全局热键过滤器
    app.installNativeEventFilter(GlobalHotkeyFilter::instance());

    LHS_Assist loginWin;
    loginWin.show();

    return app.exec();
}