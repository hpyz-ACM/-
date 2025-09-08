#include "tcpclient.h"
#include "openwidget.h"
#include <QApplication>
#include "friend.h"
#include "sharefile.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // TcpClient w;
    // w.show();

    TcpClient::getInstance().show();    //确保对象为静态，防止窗口操作时发生新连接

    // ShareFile w;
    // w.show();

    // Friend w;
    // w.show();

    // OpenWidget w;
    // w.show();

    return a.exec();
}
