#include "mytcpserver.h"
#include <QDebug>

MyTcpServer::MyTcpServer()
{

}


//单例模式实现
MyTcpServer &MyTcpServer::getInstance()
{
    static MyTcpServer instance;
    return instance;
}

void MyTcpServer::incomingConnection(qintptr socketDescriptor)
{
    qDebug() << "new client connectd";
    MyTcpSocket *pTcpSocket = new MyTcpSocket;
    pTcpSocket->setSocketDescriptor(socketDescriptor);
    m_tcpSocketList.append(pTcpSocket);

    connect(pTcpSocket, SIGNAL(offline(MyTcpSocket*))
            , this, SLOT(deleteSocket(MyTcpSocket*)));
}

bool MyTcpServer::forwardMsg(const QString caDesName, PDU *pdu)
{
    if(caDesName == NULL || pdu == NULL)
    {
        return false;
    }
    // 查找目标用户名的Socket
    for(int i = 0; i < m_tcpSocketList.size(); ++ i)
    {
        if(caDesName == m_tcpSocketList.at(i)->getName()) // 查找到
        {
            m_tcpSocketList.at(i)->write((char*)pdu, pdu->allPDULen); // 转发消息
            return true;
        }
    }

    return false;
}

QString MyTcpServer::getStrRootPath() const
{

    return m_strRootPath;
}

void MyTcpServer::setStrRootPath(const QString &strRootPath)
{

    m_strRootPath = strRootPath;
}

void MyTcpServer::deleteSocket(MyTcpSocket *mysocket)
{
    QList<MyTcpSocket*>::iterator iter = m_tcpSocketList.begin();
    for(; iter!=m_tcpSocketList.end(); iter++)
    {
        if(mysocket == *iter)
        {
            (*iter)->deleteLater(); //不能直接使用delete，避免悬空指针
            //在当前事件处理完后才会删除对象

            *iter = nullptr;
            m_tcpSocketList.erase(iter);
            break;
        }
    }
    // for(int i = 0; i<m_tcpSocketList.size(); i++)
    // {
    //     qDebug() << m_tcpSocketList.at(i)->getName();
    // }
}
