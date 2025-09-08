#ifndef MYTCPSOCKET_H
#define MYTCPSOCKET_H

#include <QTcpSocket>
#include <QDir>
#include <QFile>
#include <QTimer>
#include "protocol.h"
#include "opedb.h"

class MyTcpSocket : public QTcpSocket
{
    Q_OBJECT
public:
    explicit MyTcpSocket(QObject *parent = nullptr);
    QString getName();

signals:
    void offline(MyTcpSocket *mysocket);


public slots:
    void recvMsg();
    void clientOffline();
    void sendFileClient();  // 向客户端实际传输要下载的文件数据

private:
    QString m_strName;

    TransFile* m_uploadFile; // 上传文件的信息
    QFile *m_pDownloadFile; // 客户端要下载的文件
    QTimer *m_pTimer; // 计时器
};

#endif // MYTCPSOCKET_H
