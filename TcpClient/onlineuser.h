#ifndef ONLINEUSER_H
#define ONLINEUSER_H

#include <QWidget>
#include "protocol.h"

namespace Ui {
class Online;
}

class Online : public QWidget
{
    Q_OBJECT

public:
    explicit Online(QWidget *parent = nullptr);
    ~Online();

    void setOnlineUsers(PDU *pdu);     // 设置页面显示所有的在线用户

private slots:
    void on_addfriend_pb_clicked();

private:
    Ui::Online *ui;
};

#endif // ONLINEUSER_H
