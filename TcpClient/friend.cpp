#include "friend.h"
#include "tcpclient.h"
#include "privatechatwid.h"
#include <QInputDialog>
#include <QMessageBox>

Friend ::Friend(QWidget *parent)
    : QWidget{parent}
{
    m_pShowMsg = new QTextEdit;
    m_pFriendListWighet = new QListWidget;
    m_pInputMsg = new QLineEdit;

    m_pDeleteFriendPB = new QPushButton("删除好友");   //删除好友
    m_pFlushFriendPB = new QPushButton("刷新好友列表");  //刷新好友列表
    m_pShowUsronlinePB = new QPushButton("显示在线用户");    //显示在线用户
    m_pSearchUsrPB = new QPushButton("查找用户");    //查找用户
    m_pMsgSendPB = new QPushButton("消息发送");
    m_pPrivateChatPB = new QPushButton("私聊");

    QVBoxLayout *pRightPBVBL = new QVBoxLayout;
    pRightPBVBL->addWidget(m_pDeleteFriendPB);
    pRightPBVBL->addWidget(m_pFlushFriendPB);
    pRightPBVBL->addWidget(m_pShowUsronlinePB);
    pRightPBVBL->addWidget(m_pSearchUsrPB);
    pRightPBVBL->addWidget(m_pPrivateChatPB);

    QHBoxLayout *pTopHBL = new QHBoxLayout;
    pTopHBL->addWidget(m_pShowMsg);
    pTopHBL->addWidget(m_pFriendListWighet);
    pTopHBL->addLayout(pRightPBVBL);

    QHBoxLayout *pMsgHBL = new QHBoxLayout;
    pMsgHBL->addWidget(m_pInputMsg);
    pMsgHBL->addWidget(m_pMsgSendPB);

    m_pOnlineUser = new Online;

    QVBoxLayout *pMain = new QVBoxLayout;
    pMain->addLayout(pTopHBL);
    pMain->addLayout(pMsgHBL);
    pMain->addWidget(m_pOnlineUser);
    m_pOnlineUser->hide();

    setLayout(pMain);

    connect(m_pShowUsronlinePB, SIGNAL(clicked(bool)), this, SLOT(ShowOnlineUser()));

    // 绑定查找用户按钮与对应事件
    connect(m_pSearchUsrPB, SIGNAL(clicked(bool)),
            this, SLOT(searchUser()));
    // 绑定刷新好友列表按钮与对应事件
    connect(m_pFlushFriendPB, SIGNAL(clicked(bool)),
            this, SLOT(flushFriendList()));
    // 绑定删除好友按钮与对应事件
    connect(m_pDeleteFriendPB, SIGNAL(clicked(bool)),
            this, SLOT(deleteFriend()));
    // 私聊按钮
    connect(m_pPrivateChatPB, SIGNAL(clicked(bool)),
            this, SLOT(privateChat()));
    // 群聊发送按钮
    connect(m_pGroupSendMsgPB, SIGNAL(clicked(bool)),
            this, SLOT(groupChatSendMsg()));
}

void Friend::setOnlineUsers(PDU *pdu)
{

    if(NULL == pdu)
    {
        return ;
    }
    m_pOnlineUser->setOnlineUsers(pdu);
}

void Friend::updateFriendList(PDU *pdu)
{
    if(pdu == nullptr)
    {
        return ;
    }
    uint uiSize = pdu->caMsgLen / 36; // 注意是36，32 name + 4 online
    char caName[32] = {'\0'};
    char caOnline[4] = {'\0'};

    m_pFriendListWighet->clear(); // 清除好友列表原有数据
    for(uint i = 0; i < uiSize; ++ i)
    {
        memcpy(caName, (char*)(pdu->caMsg) + i * 36, 32);
        memcpy(caOnline, (char*)(pdu->caMsg) + 32 + i * 36, 4);
        // qDebug() << "客户端好友" << caName << " " << caOnline;
        m_pFriendListWighet->addItem(QString("%1\t%2").arg(caName).arg(strcmp(caOnline, "1") == 0?"在线":"离线"));
    }
}

QListWidget *Friend::getFriendList() const
{
    return m_pFriendListWighet;
}

void Friend::ShowOnlineUser()
{
    if(m_pOnlineUser->isHidden())
    {
        m_pOnlineUser->show();
        // 发送请求查询数据库获取在线用户
        PDU *pdu = mkPDU(0);
        pdu->caMsgType = ENUM_MSG_TYPE_ONLINE_USERS_REQUEST;
        TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
        free(pdu);
        pdu = nullptr;
    }
    else
    {
        m_pOnlineUser->hide();
    }
}

void Friend::searchUser()
{
    m_strSearchName = QInputDialog::getText(this, "搜索", "用户名："); // 通过输入子页面来获取用户输入返回一个文本类型

    if(!m_strSearchName.isEmpty())
    {
        qDebug() << "查找：" << m_strSearchName;
        PDU *pdu = mkPDU(0);
        pdu->caMsgType = ENUM_MSG_TYPE_SEARCH_USER_REQUEST;
        memcpy((char*)pdu -> caData, m_strSearchName.toStdString().c_str(), m_strSearchName.size());
        TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
        free(pdu);
        pdu = nullptr;
    }
}

void Friend::flushFriendList()
{
    QString strName = TcpClient::getInstance().getLoginName(); // 获取自己用户名

    PDU* pdu = mkPDU(0);
    pdu->caMsgType = ENUM_MSG_TYPE_FLSUH_FRIEND_REQUEST;
    strncpy(pdu -> caData, strName.toStdString().c_str(), strName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
    free(pdu);
    pdu = nullptr;
}

void Friend::deleteFriend()
{
    if(m_pFriendListWighet->currentItem() == nullptr) // 如果没有选中好友
    {
        return ;
    }
    QString friName = m_pFriendListWighet->currentItem()->text(); // 获得选中的好友用户名
    friName = friName.split("\t")[0];
    QString loginName = TcpClient::getInstance().getLoginName(); // 登录用户用户名

    qDebug() << friName;
    PDU* pdu = mkPDU(0);
    pdu->caMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST;
    strncpy(pdu -> caData, friName.toStdString().c_str(), 32);
    strncpy(pdu -> caData + 32, loginName.toStdString().c_str(), 32);
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
    free(pdu);
    pdu = nullptr;
}

void Friend::privateChat()
{
    if(nullptr == m_pFriendListWighet->currentItem()) // 如果没有选中好友
    {
        return ;
    }
    QString friName = m_pFriendListWighet->currentItem() -> text(); // 获得选中的好友用户名
    friName = friName.split("\t")[0];
    QString loginName = TcpClient::getInstance().getLoginName(); // 登录用户用户名

    privateChatWid *priChat = searchPriChatWid(friName.toStdString().c_str());

    if(priChat == nullptr) // 没找到该窗口，说明之前没有创建私聊窗口
    {
        priChat = new privateChatWid;
        priChat -> setStrChatName(friName);
        priChat -> setStrLoginName(loginName);
        // priChat -> setPriChatTitle(friName.toStdString().c_str());
        m_priChatWidList.append(priChat); // 添加入该客户端私聊List
    }
    if(priChat->isHidden()) // 如果窗口被隐藏，则让其显示
    {
        priChat->show();
    }
    if(priChat -> isMinimized()) // 如果窗口被最小化了
    {
        // qDebug() << "窗口被最小化了";
        priChat->showNormal();
    }
}

privateChatWid *Friend::searchPriChatWid(const char *chatName)
{
    for(privateChatWid *ptr:m_priChatWidList)
    {
        if(ptr->strChatName() == chatName)
        {
            return ptr;
        }
    }
    return nullptr;
}

void Friend::insertPriChatWidList(privateChatWid *priChat)
{
    m_priChatWidList.append(priChat);
}

void Friend::groupChatSendMsg()
{
    QString strMsg = m_pGroupInputLE->text();
    if(strMsg.isEmpty())
    {
        QMessageBox::warning(this, "群聊", "发送信息不能为空！");
        return ;
    }
    m_pGroupInputLE->clear(); // 清空输入框
    m_pGroupShowMsgTE->append(QString("%1 : %2").arg(TcpClient::getInstance().getLoginName()).arg(strMsg));

    PDU* pdu = mkPDU(strMsg.size() + 1);
    pdu->caMsgType = ENUM_MSG_TYPE_GROUP_CHAT_REQUEST;
    strncpy(pdu -> caData, TcpClient::getInstance().getLoginName().toStdString().c_str(), 32);
    strncpy((char*)(pdu -> caMsg), strMsg.toStdString().c_str(), strMsg.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
    free(pdu);
    pdu = nullptr;
}

void Friend::updateGroupShowMsgTE(PDU *pdu)
{
    QString strMsg = QString("%1 : %2").arg(pdu->caData).arg((char*)pdu->caMsg);
    m_pGroupShowMsgTE->append(strMsg);
}

QString Friend::getStrSearchName() const
{
    return m_strSearchName;
}

void Friend::setStrSearchName(const QString &strSearchName)
{
    m_strSearchName = strSearchName;
}
