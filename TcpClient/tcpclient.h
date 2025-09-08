#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <QWidget>
#include <QFile>
#include <QTcpSocket>
#include "protocol.h"
#include "openwidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class TcpClient;
}
QT_END_NAMESPACE

class TcpClient : public QWidget
{
    Q_OBJECT

public:
    TcpClient(QWidget *parent = nullptr);
    ~TcpClient();
    void loadConfig();

    static TcpClient &getInstance();
    QTcpSocket &getTcpSocket();

    QString getLoginName() const;
    void setLoginName(const QString &strName);

    QString getCurPath() const;
    void setStrCurPath(const QString &strCurPath);

    QString getStrRootPath() const;
    void setStrRootPath(const QString &strRootPath);


public slots:
    void showConnect();
    void recvMsg();

private slots:
//    void on_send_pd_clicked();

    void on_login_pb_clicked();

    void on_regist_pb_clicked();

    void on_logout_pb_clicked();

private:
    Ui::TcpClient *ui;
    QString m_strIP;  //IP
    quint16 m_usPort; //端口

    //连接服务器，和服务器数据交互
    QTcpSocket m_tcpSocket;
    bool m_isConnected;

    QString m_strCurrentPath;
    QString m_strLoginName;
    QString m_strRootPath;  // 用户根目录

};
#endif // TCPCLIENT_H
