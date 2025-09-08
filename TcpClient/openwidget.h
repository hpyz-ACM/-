#ifndef OPENWIDGET_H
#define OPENWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>

#include "friend.h"
#include "dealfile.h"

class OpenWidget : public QWidget
{
    Q_OBJECT
public:
    explicit OpenWidget(QWidget *parent = nullptr);
    static OpenWidget &getInstance(); // 将operatewidget设计为单例模式
    Friend *getPFriend() const;
    void setUserLabel(const char* name); // 设置登录用户信息的Label值
    DealFile *getDealFile() const;

signals:


private:
    QLabel *m_pUserLabel;       // 标识客户端登录用户信息
    QListWidget *m_ListWidget;
    Friend *m_pFriend;
    DealFile *m_pFile;

    QStackedWidget *m_pSW;

};

#endif // OPENWIDGET_H
