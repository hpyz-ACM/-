#include "mytcpsocket.h"
#include "mytcpserver.h"
#include <QDebug>
#include <QDir>
#include <QFileInfoList>

MyTcpSocket::MyTcpSocket(QObject *parent)
    : QTcpSocket{parent}
{
    m_uploadFile = new TransFile;
    m_uploadFile->bTransform = false; // 默认不是在上传文件
    m_pDownloadFile = new QFile;
    m_pTimer = new QTimer;

    connect(this, SIGNAL(readyRead())
            , this, SLOT(recvMsg()));
    qDebug() << "here";
    //服务器与客户端断开，下线操作
    connect(this, SIGNAL(disconnected())
            , this, SLOT(clientOffline()));

    connect(m_pTimer, SIGNAL(timeout()), this, SLOT(sendFileClient()));
}

QString MyTcpSocket::getName()
{
    return m_strName;
}


//接收客服端发送的信息
void MyTcpSocket::recvMsg()
{
    if(!m_uploadFile->bTransform)
    {

        qDebug() << this->bytesAvailable(); //当前可读数据
        uint allPDULen = 0;
        this->read((char*)&allPDULen, sizeof(uint));
        //qDebug() << allPDULen;
        uint caMsgLen = allPDULen - sizeof(PDU);
        PDU *pdu = mkPDU(caMsgLen);
        this->read((char*)pdu + sizeof(uint), allPDULen - sizeof(uint));
        // qDebug() << pdu->caMsgType << pdu->allPDULen << (char*)(pdu->caMsg);

        switch (pdu->caMsgType)
        {
        case ENUM_MSG_TYPE_REGIST_REQUEST:
        {
            char caName[32] = {'\0'};
            char caPwd[32] = {'\0'};
            strncpy(caName, pdu->caData,32);
            strncpy(caPwd, pdu->caData+32, 32);
            //qDebug() << caName << caPwd << pdu->caMsgType;
            bool ret = opeDB::getInstance().handleRegist(caName, caPwd);
            PDU *respdu = mkPDU(0);
            respdu->caMsgType = ENUM_MSG_TYPE_REGIST_RESPOND;
            if(ret)
            {
                strcpy(respdu->caData, REGIST_OK);
                QDir dir;
                qDebug() << "creatr dir: " << dir.mkdir(QString("./%1").arg(caName));
            }
            else
            {
                strcpy(respdu->caData, REGIST_FAILED);
            }
            //qDebug() << respdu->caMsgType;
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;
            break;
        }
        case ENUM_MSG_TYPE_LOGIN_REQUEST:
        {
            char caName[32] = {'\0'};
            char caPwd[32] = {'\0'};
            strncpy(caName, pdu->caData,32);
            strncpy(caPwd, pdu->caData+32, 32);
            bool ret = opeDB::getInstance().handleLogin(caName, caPwd);
            PDU *respdu = mkPDU(0);
            respdu->caMsgType = ENUM_MSG_TYPE_LOGIN_RESPOND;
            if(ret)
            {
                strcpy(respdu->caData, LOGIN_OK);
                m_strName = caName;
                qDebug() << caName;
            }
            else
            {
                strcpy(respdu->caData, LOGIN_FAILED);
            }
            //qDebug() << respdu->caMsgType;
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;
            break;
        }
        case ENUM_MSG_TYPE_ONLINE_USERS_REQUEST:
        {
            QStringList strList = opeDB::getInstance().handleOnlineUsers(); // 查询请求，查询数据库所有在线用户
            uint uiMsgLen = strList.size() * 32; // 消息报文的长度

            // 响应客户端
            PDU *respdu = mkPDU(uiMsgLen); // 响应消息
            respdu->caMsgType = ENUM_MSG_TYPE_ONLINE_USERS_RESPOND;
            // qDebug() << "在线用户数：" << strList.size();
            for(int i = 0; i < strList.size(); ++ i)
            {
                memcpy((char*)(respdu->caMsg) + 32 * i, strList[i].toStdString().c_str(), strList[i].size());
                // qDebug() << "所有在线用户有：" << (char*)(resPdu -> caMsg) + 32 * i;
            }
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;

        }
        case ENUM_MSG_TYPE_SEARCH_USER_REQUEST:
        {

            char caName[32] = {'\0'};
            strncpy(caName, pdu -> caData, 32);
            int ret = opeDB::getInstance().handleSearchUser(caName); // 处理请求

            // 响应客户端
            PDU *respdu = mkPDU(0); // 响应消息
            respdu->caMsgType = ENUM_MSG_TYPE_SEARCH_USER_RESPOND;
            if(ret == 1)
            {
                strcpy(respdu->caData, SEARCH_USER_OK);
            }
            else if(ret == 0)
            {
                strcpy(respdu->caData, SEARCH_USER_OFFLINE);
            }
            else
            {
                strcpy(respdu->caData, SEARCH_USER_EMPTY);
            }
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:
        {
            char addedName[32] = {'\0'};
            char sourceName[32] = {'\0'};
            // 拷贝读取的信息
            strncpy(addedName, pdu -> caData, 32);
            strncpy(sourceName, pdu -> caData + 32, 32);
            // qDebug() << "handleAddFriendRequest  " << addedName << " " << sourceName;
            int iSearchUserStatus = opeDB::getInstance().handleAddFriend(addedName, sourceName);
            // 0对方存在不在线，1对方存在在线，2不存在，3已是好友，4请求错误
            PDU* respdu = nullptr;

            switch (iSearchUserStatus) {
            case 0: // 0对方存在不在线
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
                strcpy(respdu -> caData, ADD_FRIEND_OFFLINE);
                break;
            }
            case 1: // 1对方存在在线
            {
                // 需要转发给对方请求添加好友消息
                MyTcpServer::getInstance().forwardMsg(addedName, pdu);

                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
                strcpy(respdu->caData, ADD_FRIEND_OK); // 表示加好友请求已发送
                break;
            }
            case 2: // 2用户不存在
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
                strcpy(respdu->caData, ADD_FRIEND_EMPTY);
                break;
            }
            case 3: // 3已是好友
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
                strcpy(respdu->caData, ADD_FRIEND_EXIST);
                break;
            }
            case 4: // 4请求错误
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
                strcpy(respdu->caData, UNKNOWN_ERROR);
                break;
            }
            default:
                break;
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;
            break;

        }
        case ENUM_MSG_TYPE_ADD_FRIEND_AGREE:
        {
            char addedName[32] = {'\0'};
            char sourceName[32] = {'\0'};
            // 拷贝读取的信息
            strncpy(addedName, pdu -> caData, 32);
            strncpy(sourceName, pdu -> caData + 32, 32);

            // 将新的好友关系信息写入数据库
            opeDB::getInstance().handleAddFriendAgree(addedName, sourceName);

            // 服务器需要转发给发送好友请求方其被同意的消息
            MyTcpServer::getInstance().forwardMsg(sourceName, pdu);
            break;
        }
        case ENUM_MSG_TYPE_ADD_FRIEND_REJECT:
        {

            char sourceName[32] = {'\0'};
            // 拷贝读取的信息
            strncpy(sourceName, pdu -> caData + 32, 32);
            // 服务器需要转发给发送好友请求方其被拒绝的消息
            MyTcpServer::getInstance().forwardMsg(sourceName, pdu);

            break;
        }
        case ENUM_MSG_TYPE_FLSUH_FRIEND_REQUEST:
        {
            char caName[32] = {'\0'};

            strncpy(caName, pdu -> caData, 32);

            QStringList strList = opeDB::getInstance().handleFlushFriend(caName);
            uint uiMsgLen = strList.size() / 2 * 36; // 36 char[32] 好友名字+ 4 int 在线状态

            PDU* respdu = mkPDU(uiMsgLen);
            respdu->caMsgType = ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND;
            for(int i = 0; i * 2 < strList.size(); ++ i)
            {
                strncpy((char*)(respdu->caMsg) + 36 * i, strList.at(i * 2).toStdString().c_str(), 32);
                strncpy((char*)(respdu->caMsg) + 36 * i + 32, strList.at(i * 2 + 1).toStdString().c_str(), 4);
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST:
        {
            char deletedName[32] = {'\0'};
            char sourceName[32] = {'\0'};
            // 拷贝读取的信息
            strncpy(deletedName, pdu -> caData, 32);
            strncpy(sourceName, pdu -> caData + 32, 32);
            bool ret = opeDB::getInstance().handleDeleteFriend(deletedName, sourceName);

            // 给请求删除方消息提示，以返回值形式
            PDU *respdu = mkPDU(0);
            respdu->caMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND;
            if(ret)
            {
                strncpy(respdu -> caData, DEL_FRIEND_OK, 32);
            }
            else
            {
                strncpy(respdu -> caData, DEL_FRIEND_FAILED, 32);
            }

            // 给被删除方消息提示，如果在线的话
            MyTcpServer::getInstance().forwardMsg(deletedName, pdu);


            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST:
        {
            char chatedName[32] = {'\0'};
            char sourceName[32] = {'\0'};
            // 拷贝读取的信息
            strncpy(chatedName, pdu -> caData, 32);
            strncpy(sourceName, pdu -> caData + 32, 32);
            qDebug() << "handlePrivateChatRequest  " << chatedName << " " << sourceName;

            PDU* respdu = nullptr;

            // 转发给对方消息  0对方存在不在线，1对方存在在线
            bool ret = MyTcpServer::getInstance().forwardMsg(chatedName, pdu);

            // 发送失败则给发送者消息
            if(!ret)// 0对方不在线
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND;
                strcpy(respdu->caData, PRIVATE_CHAT_OFFLINE);
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;

        }
        case ENUM_MSG_TYPE_GROUP_CHAT_REQUEST:
        {
            QStringList strList = opeDB::getInstance().handleFlushFriend(pdu->caData); // 查询请求，查询数据库所有在线用户

            for(QString strName:strList)
            {
                MyTcpServer::getInstance().forwardMsg(strName, pdu);
            }

            break;
        }
        case ENUM_MSG_TYPE_CREATE_DIR_REQUEST:
        {
            QDir dir;
            QString strCurrentPath = QString("%1").arg((char*)(pdu->caMsg));
            bool ret = dir.exists(strCurrentPath);
            PDU *respdu = nullptr;
            if(ret) //当前目录存在
            {
                char caNewDir[32] = {'\0'};
                memcpy(caNewDir, pdu->caData+32, 32);
                QString strNewPath = strCurrentPath + "/" + caNewDir;   //连接成新路径
                qDebug() << strNewPath;
                ret = dir.exists(strNewPath);
                if(ret) //文件夹已存在
                {
                    respdu = mkPDU(0);
                    respdu->caMsgType = ENUM_MSG_TYPE_CREATE_DIR_REQUEST;
                    strcpy(respdu->caData, DIR_EXIST);
                }
                else
                {
                    dir.mkdir(strNewPath);
                    respdu = mkPDU(0);
                    respdu->caMsgType = ENUM_MSG_TYPE_CREATE_DIR_REQUEST;
                    strcpy(respdu->caData, CREATE_DIR_OK);
                }
            }
            else
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_CREATE_DIR_REQUEST;
                strcpy(respdu->caData, DIR_NO_EXIST);
            }
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;
            break;
        }
        case ENUM_MSG_TYPE_DELETE_DIR_REQUEST:
        {
            char caName[32] = {'\0'};
            PDU *respdu = mkPDU(0);
            strcpy(caName, pdu->caData);
            char *pPath = new char[pdu->caMsgLen];
            memcpy(pPath, pdu->caMsg, pdu->caMsgLen);
            QString strPath = QString("%1/%2").arg(pPath).arg(caName);  //获取完整的文件夹路径
            qDebug() << strPath;

            QFileInfo fileInfo(strPath);
            bool ret = false;
            if(fileInfo.isDir())
            {
                QDir dir;
                dir.setPath(strPath);
                ret = dir.removeRecursively();
            }
            if(ret)
            {
                respdu->caMsgType = ENUM_MSG_TYPE_DELETE_DIR_RESPOND;
                memcpy(respdu->caData, DELETE_DIR_OK, strlen(DELETE_DIR_OK));

            }
            else
            {

                respdu->caMsgType = ENUM_MSG_TYPE_DELETE_DIR_RESPOND;
                memcpy(respdu->caData, DELETE_DIR_FAILURED, strlen(DELETE_DIR_FAILURED));
            }
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_REFRESH_DIR_REQUEST:
        {
            char *pCurrentPath = new char[pdu->caMsgLen];
            memcpy(pCurrentPath, pdu->caMsg, pdu->caMsgLen);
            QDir dir(pCurrentPath);
            qDebug() << pCurrentPath;
            QFileInfoList fileInfoList = dir.entryInfoList();
            int fileCount =fileInfoList.size();
            PDU *respdu = mkPDU(sizeof(FileInfo) * fileCount);
            respdu->caMsgType = ENUM_MSG_TYPE_REFRESH_DIR_RESPOND;
            FileInfo *pFileInfo = nullptr;
            QString strFileName;
            for(int i = 0; i < fileInfoList.size(); i++)
            {
                pFileInfo = (FileInfo*)(respdu->caMsg) + i; //使用响应的数据构造，不使用原始数据
                strFileName = fileInfoList[i].fileName();

                //qDebug() << strFileName;

                memcpy(pFileInfo->caName, strFileName.toStdString().c_str(), strFileName.size());
                if(fileInfoList[i].isDir())
                {
                    pFileInfo->FileType = 0;
                }
                else if(fileInfoList[i].isFile())
                {
                    pFileInfo->FileType = 1;
                }

                qDebug() << pFileInfo->caName << pFileInfo->FileType;

                qDebug() << fileInfoList[i].fileName()
                         << fileInfoList[i].size()
                         << "是否文件夹：" << fileInfoList[i].isDir()
                         << "是否文件：" << fileInfoList[i].isFile();
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_RENAME_DIR_REQUEST:
        {
            char caOldName[32] = {'\0'};
            char caNewName[32] = {'\0'};
            strncpy(caOldName, pdu->caData, 32);
            strncpy(caNewName, pdu->caData+32, 32);

            char *pPath = new char[pdu->caMsgLen];
            memcpy(pPath, pdu->caMsg, pdu->caMsgLen);

            QString strOldPath = QString("%1/%2").arg(pPath).arg(caOldName);
            QString strNewPath = QString("%1/%2").arg(pPath).arg(caNewName);

            qDebug() <<strOldPath;
            qDebug() << strNewPath;

            QDir dir;
            bool ret = dir.rename(strOldPath, strNewPath);
            PDU *respdu = mkPDU(0);
            respdu->caMsgType = ENUM_MSG_TYPE_RENAME_DIR_RESPOND;
            if(ret)
            {
                strcpy(respdu->caData, RENAME_DIR_OK);
            }
            else
            {
                strcpy(respdu->caData, RENAME_DIR_FAILURED);
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_ENTER_DIR_REQUEST:
        {
            char caEnterName[32] = {'\0'};
            strncpy(caEnterName, pdu->caData, 32);

            char *pPath = new char[pdu->caMsgLen];
            memcpy(pPath, pdu->caMsg, pdu->caMsgLen);

            qDebug() << caEnterName;
            qDebug() <<pPath;

            // bool isSame = true;
            // for(int i = strlen(pPath) - 1; pPath[i] != '/'; i--)
            // {
            //     for(int j = strlen(caEnterName) - 1; j >= 0 ; j--)
            //     {
            //         if(caEnterName[j] != pPath[i])
            //         {
            //             isSame = false;
            //             break;
            //         }
            //         if(!isSame)
            //         {
            //             break;
            //         }
            //     }

            // }
            // QString strPath = nullptr;
            // if(isSame)
            // {
            //     strPath = QString("%1").arg(pPath);
            // }
            // else
            // {
            //     strPath = QString("%1/%2").arg(pPath).arg(caEnterName);
            // }
            QString strPath = QString("%1/%2").arg(pPath).arg(caEnterName);

            qDebug() << strPath << " 1 " ;
            QFileInfo fileInfo(strPath);
            PDU *respdu = nullptr;
            qDebug() << fileInfo.isDir();
            qDebug() <<fileInfo.isFile();
            if(fileInfo.isDir())
            {
                QDir dir(pPath);
                QFileInfoList fileInfoList = dir.entryInfoList();
                int fileCount =fileInfoList.size();
                respdu = mkPDU(sizeof(FileInfo) * fileCount);
                respdu->caMsgType = ENUM_MSG_TYPE_REFRESH_DIR_RESPOND;
                FileInfo *pFileInfo = nullptr;
                QString strFileName;
                for(int i = 0; i < fileInfoList.size(); i++)
                {
                    pFileInfo = (FileInfo*)(respdu->caMsg) + i; //使用响应的数据构造，不使用原始数据
                    strFileName = fileInfoList[i].fileName();

                    qDebug() << strFileName;

                    memcpy(pFileInfo->caName, strFileName.toStdString().c_str(), strFileName.size());
                    if(fileInfoList[i].isDir())
                    {
                        pFileInfo->FileType = 0;
                    }
                    else if(fileInfoList[i].isFile())
                    {
                        pFileInfo->FileType = 1;
                    }

                    // qDebug() << pFileInfo->caName << pFileInfo->FileType;

                    // qDebug() << fileInfoList[i].fileName()
                    //          << fileInfoList[i].size()
                    //          << "是否文件夹：" << fileInfoList[i].isDir()
                    //          << "是否文件：" << fileInfoList[i].isFile();
                }

                write((char*)respdu, respdu->allPDULen);  //数据发送
                free(respdu);
                respdu = nullptr;
            }
            else if(fileInfo.isFile())
            {
                respdu = mkPDU(0);
                respdu->caMsgType = ENUM_MSG_TYPE_ENTER_DIR_RESPOND;
                strcpy(respdu->caData, ENTER_DIR_FAILURED);


                write((char*)respdu, respdu->allPDULen);  //数据发送
                free(respdu);
                respdu = nullptr;
            }

            break;
        }
        case ENUM_MSG_TYPE_UPLOAD_FILE_REQUEST:
        {
            char pPath[pdu->caMsgLen];
            char caFileName[32] = {'\0'};
            qint64 fileSize = 0;

            strncpy(pPath, (char*)pdu->caMsg, pdu->caMsgLen);
            sscanf(pdu -> caData, "%s %lld", caFileName, &fileSize);
            QString strFilePath = QString("%1/%2").arg(pPath).arg(caFileName); // 文件路径
            qDebug() << "上传文件路径：" << strFilePath;

            PDU* resPdu = mkPDU(0);
            resPdu->caMsgType = ENUM_MSG_TYPE_UPLOAD_FILE_RESPOND;

            m_uploadFile->file.setFileName(strFilePath); // 设置要上传的文件名
            if(m_uploadFile->file.open(QIODevice::WriteOnly)) // 以只写的方式打开文件，文件如果不存在会自动创建
            {
                m_uploadFile->bTransform = true; // 正在上传文件状态
                m_uploadFile->iTotalSize = fileSize;
                m_uploadFile->iReceivedSize = 0;

                memcpy(resPdu -> caData, UPLOAD_FILE_START, 32);
            }
            else // 打开文件失败
            {
                memcpy(resPdu -> caData, UPLOAD_FILE_FAILURED, 32);
            }
            break;
        }
        case ENUM_MSG_TYPE_DELETE_FILE_REQUEST:
        {          
            char caName[32] = {'\0'};
            PDU *respdu = mkPDU(0);
            strcpy(caName, pdu->caData);
            char *pPath = new char[pdu->caMsgLen];
            memcpy(pPath, pdu->caMsg, pdu->caMsgLen);
            QString strPath = QString("%1/%2").arg(pPath).arg(caName);  //获取完整的文件夹路径
            qDebug() << strPath;

            QFileInfo fileInfo(strPath);
            bool ret = false;
            if(fileInfo.isFile())
            {
                QDir dir;
                ret = dir.remove(strPath);
            }
            if(ret)
            {
                respdu = mkPDU(strlen(DELETE_FILE_OK)+1);
                respdu->caMsgType = ENUM_MSG_TYPE_DELETE_FILE_RESPOND;
                memcpy(respdu->caData, DELETE_DIR_OK, strlen(DELETE_FILE_OK));

            }
            else
            {
                respdu = mkPDU(strlen(DELETE_FILE_FAILURED)+1);
                respdu->caMsgType = ENUM_MSG_TYPE_DELETE_FILE_RESPOND;
                memcpy(respdu->caData, DELETE_DIR_FAILURED, strlen(DELETE_FILE_FAILURED));
            }
            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }
        case ENUM_MSG_TYPE_DOWNLOAD_FILE_REQUEST:
        {
            // char caName[32] = {'\0'};
            // PDU *respdu = mkPDU(0);
            // strcpy(caName, pdu->caData);
            // char *pPath = new char[pdu->caMsgLen];
            // memcpy(pPath, pdu->caMsg, pdu->caMsgLen);
            // QString strPath = QString("%1/%2").arg(pPath).arg(caName);  //获取完整的文件夹路径
            // qDebug() << strPath;
            // delete []pPath;
            // pPath = nullptr;

            // QFileInfo fileInfo(strPath);
            // qint64 fileSize = fileInfo.size();
            // respdu->caMsgType = ENUM_MSG_TYPE_DOWNLOAD_FILE_RESPOND;
            // sprintf((char*)respdu->caMsg, "%s %lld", caName, fileSize);


            char caFileName[32] = {'\0'};
            char caCurPath[pdu->caMsgLen];
            memcpy(caFileName, pdu->caData, 32);
            memcpy(caCurPath, (char*)pdu->caMsg, pdu->caMsgLen);
            QString strDownloadFilePath = QString("%1/%2").arg(caCurPath).arg(caFileName);

            m_pDownloadFile->setFileName(strDownloadFilePath);

            qDebug() << "下载文件：" << strDownloadFilePath;
            qint64 fileSize = m_pDownloadFile->size();

            PDU *respdu = nullptr;
            if(m_pDownloadFile->open(QIODevice::ReadOnly))
            {
                respdu = mkPDU(32 + sizeof (qint64) + 5);

                respdu->caMsgType = ENUM_MSG_TYPE_DOWNLOAD_FILE_RESPOND;
                strncpy(respdu->caData, DOWNLOAD_FILE_START, 32);
                sprintf((char*)respdu->caMsg, "%s %lld", caFileName, fileSize);
                m_pTimer->start(1000); // 开始计时器1000ms
                qDebug() << (char*)respdu->caMsg;
            }
            else // 打开文件失败
            {
                respdu = mkPDU(0);

                respdu->caMsgType = ENUM_MSG_TYPE_DOWNLOAD_FILE_RESPOND;
                strncpy(respdu -> caData, DOWNLOAD_FILE_FAILURED, 32);
            }

            write((char*)respdu, respdu->allPDULen);  //数据发送
            free(respdu);
            respdu = nullptr;

            break;
        }

        default:
            break;
        }

        free(pdu);
        pdu = nullptr;
    }
    else
    {
        // 接收数据
        QByteArray baBuffer = this -> readAll();
        m_uploadFile->file.write(baBuffer); // 文件在上一个请求已经打开了
        m_uploadFile->iReceivedSize += baBuffer.size();
        PDU* resPdu = nullptr;

        qDebug() << "上传文件中：" << m_uploadFile->iReceivedSize;

        if(m_uploadFile->iReceivedSize == m_uploadFile->iTotalSize)
        {
            m_uploadFile->file.close(); // 关闭文件
            m_uploadFile->bTransform = false;

            resPdu = mkPDU(0);
            resPdu -> caMsgType = ENUM_MSG_TYPE_UPLOAD_FILE_RESPOND;
            strncpy(resPdu -> caData, UPLOAD_FILE_OK, 32);
        }
        else if(m_uploadFile -> iReceivedSize > m_uploadFile->iTotalSize)
        {
            m_uploadFile->file.close(); // 关闭文件
            m_uploadFile->bTransform = false;

            resPdu = mkPDU(0);
            resPdu -> caMsgType = ENUM_MSG_TYPE_UPLOAD_FILE_RESPOND;
            strncpy(resPdu -> caData, UPLOAD_FILE_FAILURED, 32);
        }

        // 响应客户端
        if(nullptr != resPdu)
        {
            // qDebug() << resPdu -> uiMsgType << " " << resPdu ->caData;
            this -> write((char*)resPdu, resPdu -> allPDULen);
            // 释放空间
            free(resPdu);
            resPdu = nullptr;
        }
    }


}

void MyTcpSocket::clientOffline()
{
    //qDebug() << m_strName.toStdString().c_str();
    opeDB::getInstance().handleOffline(m_strName.toStdString().c_str());
    emit offline(this);
}

void MyTcpSocket::sendFileClient()
{
    m_pTimer->stop(); // 停止计时器
    // 循环传输数据
    char *pData = new char[4096];
    qint64 ret = 0; // 实际读取文件大小

    while(true)
    {
        ret = m_pDownloadFile->read(pData, 4096);
        if (ret > 0 && ret <= 4096)
        {
            this->write(pData, ret);
        }
        else if (ret == 0)
        { // 发送完成
            break;
        }
        else
        {
            qDebug() << "发送文件数据给客户端出错！";
            break;
        }
    }

    m_pDownloadFile->close(); // 关闭文件
    delete[] pData;
    pData = nullptr;
    m_pDownloadFile->setFileName(""); // 清除上传文件夹名，以免影响之后上传操作
}
