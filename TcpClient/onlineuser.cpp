#include "onlineuser.h"
#include "ui_onlineuser.h"
#include "tcpclient.h"
#include <QDebug>
#include <QMessageBox>

Online::Online(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Online)
{
    ui->setupUi(this);
}

Online::~Online()
{
    delete ui;
}

void Online::setOnlineUsers(PDU *pdu)
{
    if(pdu == nullptr)
    {
        return ;
    }
    // 处理pdu的Msg部分，将所有在线用户显示出来
    uint uiSize = pdu->caMsgLen / 32; // 消息Msg部分包含的用户数
    char caTmp[32];

    ui->onlineuser_listWidget->clear();// 清除之前在线用户列表的旧数据
    for(uint i = 0; i < uiSize; ++ i)
    {
        memcpy(caTmp, (char*)(pdu->caMsg) + 32 * i, 32);
        // qDebug() << "在线用户：" << caTmp;

        // 补充：不显示自己信息，防止之后添加自己为好友等操作错误
        if(strcmp(caTmp, TcpClient::getInstance().getLoginName().toStdString().c_str()) == 0)
        {
            continue;
        }
        ui->onlineuser_listWidget->addItem(caTmp);
    }
}

void Online::on_addfriend_pb_clicked()
{
    QListWidgetItem *pItem = ui ->onlineuser_listWidget->currentItem();
    if(pItem == nullptr)
    {
        QMessageBox::warning(this, "添加好友", "请选择要添加的好友！");
        return ;
    }

    QString strAddName = pItem->text(); // 获得要添加好友用户名
    QString strLoginName = TcpClient::getInstance().getLoginName();           // 该用户自己用户名
    PDU* pdu = mkPDU(0);

    qDebug() << "on_addfriend_pb_clicked  " << strAddName << " " << strLoginName;
    pdu->caMsgType = ENUM_MSG_TYPE_ADD_FRIEND_REQUEST;
    memcpy(pdu->caData, strAddName.toStdString().c_str(), strAddName.size());
    memcpy(pdu->caData + 32, strLoginName.toStdString().c_str(), strLoginName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
    free(pdu);
    pdu = nullptr;
}

