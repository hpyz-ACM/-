#include "tcpclient.h"
#include "ui_tcpclient.h"
#include <QByteArray>
#include <QDebug>
#include <QMessageBox>
#include <QHostAddress>

TcpClient::TcpClient(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TcpClient), m_isConnected(false)
{
    ui->setupUi(this);
    resize(300,200);

    loadConfig();

    //连接服务器
    connect(&m_tcpSocket, SIGNAL(connected())
            , this, SLOT(showConnect()));

    //接收服务器返回的信息
    connect(&m_tcpSocket, SIGNAL(readyRead())
            , this, SLOT(recvMsg()));

    //服务器连接
    m_tcpSocket.connectToHost(QHostAddress(m_strIP),m_usPort);
}

TcpClient::~TcpClient()
{
    delete ui;
}

void TcpClient::loadConfig()
{
    QFile file(":/client.config");
    if (file.open(QIODevice::ReadOnly))
    {
        QByteArray baData = file.readAll();
        QString strData = baData.toStdString().c_str();
 //       qDebug() << strData;
        file.close();
        strData.replace("\r\n", " ");
//        qDebug() << strData;
        QStringList strList = strData.split(" ");
        m_strIP = strList.at(0);
        m_usPort = strList.at(1).toUShort();
        qDebug() << "IP:" << m_strIP << " port:" << m_usPort;
    }
    else
    {
        QMessageBox::critical(this, "open config", "open config failed");
    }
}

TcpClient &TcpClient::getInstance()
{
    static TcpClient instance;
    return instance;

}

QTcpSocket &TcpClient::getTcpSocket()
{
    return m_tcpSocket;
}

QString TcpClient::getLoginName() const
{

    return m_strLoginName;
}

void TcpClient::setLoginName(const QString &strName)
{
    m_strLoginName = strName;
}

QString TcpClient::getCurPath() const
{

    return m_strCurrentPath;
}

void TcpClient::setStrCurPath(const QString &strCurPath)
{
    m_strCurrentPath = strCurPath;
}

QString TcpClient::getStrRootPath() const
{
    return m_strRootPath;
}

void TcpClient::setStrRootPath(const QString &strRootPath)
{
    m_strRootPath = strRootPath;
}

void TcpClient::showConnect()
{
    QMessageBox::information(this, "连接服务器", "连接服务器成功");
}

void TcpClient::recvMsg()
{
    // 如果处于接收文件数据的状态
    TransFile *transFile = OpenWidget::getInstance().getDealFile()->getDownloadFileInfo();
    if(transFile->bTransform)
    {
        QByteArray baBuffer = m_tcpSocket.readAll();
        transFile->file.write(baBuffer);

        transFile->iReceivedSize += baBuffer.size();
        if(transFile->iReceivedSize == transFile->iTotalSize)
        {

            QMessageBox::information(this, "下载文件", "下载文件成功！");
            transFile->file.close();
            transFile->file.setFileName("");
            transFile->bTransform = false;
            transFile->iTotalSize = 0;
            transFile->iReceivedSize = 0;
        }
        else if(transFile->iReceivedSize > transFile->iTotalSize)
        {
            QMessageBox::warning(this, "下载文件", "下载文件失败！");
            transFile->file.close();
            transFile->file.setFileName("");
            transFile->bTransform = false;
            transFile->iTotalSize = 0;
            transFile->iReceivedSize = 0;
        }
        return ;
    }

    // qDebug() << m_tcpSocket.bytesAvailable(); //当前可读数据
    uint allPDULen = 0;
    m_tcpSocket.read((char*)&allPDULen, sizeof(uint));
    //qDebug() << allPDULen;
    uint caMsgLen = allPDULen - sizeof(PDU);
    PDU *pdu = mkPDU(caMsgLen);
    m_tcpSocket.read((char*)pdu + sizeof(uint), allPDULen - sizeof(uint));
    // qDebug() << pdu->caMsgType << pdu->allPDULen << (char*)(pdu->caMsg);

    switch (pdu->caMsgType)
    {
        case ENUM_MSG_TYPE_REGIST_RESPOND:
        {
            //qDebug() << ENUM_MSG_TYPE_REGIST_RESPOND;
            if(strcmp(pdu->caData, REGIST_OK) == 0)
            {
                QMessageBox::information(this, "注册", "注册成功");
            }
            else if(strcmp(pdu->caData, REGIST_FAILED) == 0)
            {
                QMessageBox::warning(this, "注册", "注册失败");
            }
            break;
        }
        case ENUM_MSG_TYPE_LOGIN_RESPOND:
        {
            //qDebug() << ENUM_MSG_TYPE_LOGIN_RESPOND;
            if(strcmp(pdu->caData, LOGIN_OK) == 0)
            {
                m_strCurrentPath = QString("./%1").arg(m_strLoginName);
                m_strRootPath = m_strCurrentPath;
                qDebug() << m_strCurrentPath;
                QMessageBox::information(this, "登录", "登录成功");
                OpenWidget::getInstance().show();
                hide();
            }
            else if(strcmp(pdu->caData, LOGIN_FAILED) == 0)
            {
                QMessageBox::warning(this, "登录", "登录失败");
            }
            break;
        }
        case ENUM_MSG_TYPE_ONLINE_USERS_RESPOND:
        {
            OpenWidget::getInstance().getPFriend()->setOnlineUsers(pdu);
            break;
        }
        case ENUM_MSG_TYPE_SEARCH_USER_REQUEST:
        {
            if(0 == strcmp(SEARCH_USER_OK, pdu->caData))
            {
                QMessageBox::information(this, "查找", OpenWidget::getInstance().getPFriend()->getStrSearchName() + SEARCH_USER_OK);
            }
            else if(0 == strcmp(SEARCH_USER_OFFLINE, pdu->caData))
            {
                QMessageBox::information(this, "查找", OpenWidget::getInstance().getPFriend()->getStrSearchName() + SEARCH_USER_OFFLINE);
            }
            else if(0 == strcmp(SEARCH_USER_EMPTY, pdu->caData))
            {
                QMessageBox::warning(this, "查找", OpenWidget::getInstance().getPFriend()->getStrSearchName() + SEARCH_USER_EMPTY);
            }
            break;

        }
        case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:
        {
            char sourceName[32]; // 获取发送方用户名
            strncpy(sourceName, pdu->caData + 32, 32);
            int ret = QMessageBox::information(this, "好友申请", QString("%1 想添加您为好友，是否同意？").arg(sourceName),
                                               QMessageBox::Yes, QMessageBox::No); // 后面两个参数是为QMessage默认支持两个按钮来设置枚举值
            PDU* respdu = mkPDU(0);

            strncpy(respdu -> caData, pdu->caData, 32); // 被加好友者用户名
            strncpy(respdu -> caData + 32, pdu->caData + 32, 32); // 加好友者用户名
            // qDebug() << "同意加好友吗？" << resPdu -> caData << " " << resPdu -> caData + 32;
            if(ret == QMessageBox::Yes) // 同意加好友
            {
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_AGREE;
            }
            else
            {
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_REJECT;
            }
            m_tcpSocket.write((char*)respdu, respdu->allPDULen); // 发送给服务器消息，由服务器写入数据库并转发给用户

            break;

        }
        case ENUM_MSG_TYPE_ADD_FRIEND_AGREE:
        {
            QMessageBox::information(this, "添加好友", QString("%1 已同意您的好友申请！").arg(pdu -> caData));
            break;

        }
        case ENUM_MSG_TYPE_ADD_FRIEND_REJECT: // 对方拒绝加好友
        {
            QMessageBox::information(this, "添加好友", QString("%1 已拒绝您的好友申请！").arg(pdu -> caData));
            break;
        }
        case ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND: // 刷新好友响应
        {
            OpenWidget::getInstance().getPFriend()->updateFriendList(pdu);
            break;
        }
        case ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND: // 删除好友响应
        {
            QMessageBox::information(this, "删除好友", pdu -> caData);
            break;
        }
        case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST: // 处理服务器转发过来的删除好友请求
        {
            char sourceName[32]; // 获取发送方用户名
            strncpy(sourceName, pdu -> caData + 32, 32);
            QMessageBox::information(this, "删除好友", QString("%1 已删除与您的好友关系！").arg(sourceName));
            break;
        }
        case ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND: // 私聊好友消息响应（发送消息是否成功）
        {
            if(strcmp(PRIVATE_CHAT_OFFLINE, pdu -> caData) == 0) // 发送消息失败
            {
                QMessageBox::information(this, "私聊", PRIVATE_CHAT_OFFLINE);
            }
            break;
        }
        case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST: // 私聊好友消息请求（接收消息）
        {
            char sourceName[32]; // 获取发送方用户名
            strncpy(sourceName, pdu -> caData + 32, 32);
            privateChatWid *priChatW = OpenWidget::getInstance().getPFriend()->searchPriChatWid(sourceName);
            if(NULL == priChatW)
            {
                priChatW = new privateChatWid;
                priChatW -> setStrChatName(sourceName);
                priChatW -> setStrLoginName(m_strLoginName);
                // priChatW -> setPriChatTitle(sourceName);
                OpenWidget::getInstance().getPFriend()->insertPriChatWidList(priChatW);
            }
            priChatW->updateShowMsgTE(pdu);
            priChatW->show();
            if(priChatW->isMinimized()) // 如果窗口被最小化了
            {
                priChatW->showNormal();
            }
            break;
        }
        case ENUM_MSG_TYPE_GROUP_CHAT_REQUEST: // 群发好友信息请求（接收消息）
        {
            OpenWidget::getInstance().getPFriend()->updateGroupShowMsgTE(pdu);
            break;
        }
        case ENUM_MSG_TYPE_CREATE_DIR_RESPOND:
        {
            QMessageBox::information(this, "创建文件夹", pdu->caData);
            break;
        }
        case ENUM_MSG_TYPE_DELETE_DIR_RESPOND:
        {
            QMessageBox::information(this, "删除文件夹", pdu->caData);
            break;

        }
        case ENUM_MSG_TYPE_REFRESH_DIR_RESPOND:
        {
            OpenWidget::getInstance().getDealFile()->updateFielList(pdu);
            QString strEnterDir = OpenWidget::getInstance().getDealFile()->enterDir();
            if(!strEnterDir.isEmpty())
            {
                m_strCurrentPath = m_strCurrentPath + "/" + strEnterDir;
            }
            break;
        }
        case ENUM_MSG_TYPE_RENAME_DIR_RESPOND:
        {
            QMessageBox::information(this, "重命名文件夹", pdu->caData);
            break;
        }
        case ENUM_MSG_TYPE_ENTER_DIR_RESPOND:
        {
            OpenWidget::getInstance().getDealFile()->clearEnterDir();
            QMessageBox::information(this, "进入文件夹", pdu->caData);
            break;
        }
        case ENUM_MSG_TYPE_UPLOAD_FILE_RESPOND:
        {
            QMessageBox::information(this, "上传文件", pdu->caData);
            break;
        }
        case ENUM_MSG_TYPE_DELETE_FILE_RESPOND:
        {
            QMessageBox::information(this, "删除文件", pdu->caData);
            break;
        }
        case ENUM_MSG_TYPE_DOWNLOAD_FILE_RESPOND:
        {
            if(strcmp(DOWNLOAD_FILE_START, pdu->caData) == 0) // 开始下载文件数据内容
            {
                // TransFile *transFile = OperateWidget::getInstance().getPFileSystem()->getDownloadFileInfo();
                qint64 ifileSize = 0;
                char strFileName[32];
                sscanf((char*)pdu->caMsg, "%s %lld", strFileName, &ifileSize);
                qDebug() << "下载文件中：" << strFileName << ifileSize;

                if(strlen(strFileName) > 0 && transFile->file.open(QIODevice::WriteOnly))
                {
                    transFile->bTransform = true;
                    transFile->iTotalSize = ifileSize;
                    transFile->iReceivedSize = 0;
                }
                else
                {
                    QMessageBox::warning(this, "下载文件", "下载文件失败！");
                }
            }
            else if(strcmp(DOWNLOAD_FILE_OK, pdu->caData) == 0) // 下载文件成功
            {
                QMessageBox::information(this, "下载文件", pdu->caData);
            }
            else if(strcmp(DOWNLOAD_FILE_FAILURED, pdu->caData) == 0) // 下载失败
            {
                QMessageBox::warning(this, "下载文件", pdu->caData);
            }

            break;
        }

        default:
            break;
    }

    free(pdu);
    pdu = nullptr;
}

#if 0
void TcpClient::on_send_pd_clicked()
{
    QString strMsg = ui->lineEdit->text();
    if(!strMsg.isEmpty())
    {
        PDU *pdu = mkPDU(strMsg.size()+1);
        memcpy(pdu->caMsg, strMsg.toStdString().c_str(), strMsg.size());
        m_tcpSocket.write((char*)pdu, pdu->allPDULen);
        free(pdu);
        pdu = nullptr;
    }
    else
    {
        QMessageBox::warning(this, "信息发送", "发送的信息不能为空！");
    }
}
#endif

//登录操作
void TcpClient::on_login_pb_clicked()
{
    QString strName = ui->name_line->text();
    QString strPwd = ui->pwd_line->text();
    if(!strName.isEmpty() && !strPwd.isEmpty())
    {
        m_strLoginName = strName;
        PDU *pdu = mkPDU(0);
        pdu->caMsgType = ENUM_MSG_TYPE_LOGIN_REQUEST;
        strncpy(pdu->caData, strName.toStdString().c_str(), 32);
        strncpy(pdu->caData+32, strPwd.toStdString().c_str(), 32);
        m_tcpSocket.write((char*)pdu, pdu->allPDULen);  //数据发送
        free(pdu);
        pdu = nullptr;

    }
    else
    {
        QMessageBox::critical(this, "登录", "登录失败：用户名或密码为空");
    }
}

//注册操作
void TcpClient::on_regist_pb_clicked()
{
    QString strName = ui->name_line->text();
    QString strPwd = ui->pwd_line->text();
    if(!strName.isEmpty() && !strPwd.isEmpty())
    {
        PDU *pdu = mkPDU(0);
        pdu->caMsgType = ENUM_MSG_TYPE_REGIST_REQUEST;
        strncpy(pdu->caData, strName.toStdString().c_str(), 32);
        strncpy(pdu->caData+32, strPwd.toStdString().c_str(), 32);
        m_tcpSocket.write((char*)pdu, pdu->allPDULen);  //数据发送
        free(pdu);
        pdu = nullptr;

    }
    else
    {
        QMessageBox::critical(this, "注册", "注册失败：用户名或密码为空");
    }
}

//注销操作
void TcpClient::on_logout_pb_clicked()
{

}

