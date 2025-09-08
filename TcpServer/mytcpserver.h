#ifndef MYTCPSERVER_H
#define MYTCPSERVER_H

#include <QTcpServer>
#include <QList>
#include "mytcpsocket.h"

class MyTcpServer : public QTcpServer
{
    Q_OBJECT
    //使用Q_OBJECT宏和QObject继承才能支持信号槽
public:
    MyTcpServer();

    static MyTcpServer &getInstance();

    void incomingConnection(qintptr socketDescriptor);

    bool forwardMsg(const QString caDesName, PDU *pdu); // 服务器转发给其他客户端消息

    QString getStrRootPath() const;
    void setStrRootPath(const QString &strRootPath);

public slots:
    void deleteSocket(MyTcpSocket *mysocket);

private:
    QList<MyTcpSocket*> m_tcpSocketList; // 存储服务器所有已经建立的Socket连接
    QString m_strRootPath; // 文件系统根目录

};

#endif // MYTCPSERVER_H
