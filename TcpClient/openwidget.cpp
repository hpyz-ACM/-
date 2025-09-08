#include "openwidget.h"

OpenWidget::OpenWidget(QWidget *parent)
    : QWidget{parent}
{
    m_ListWidget = new QListWidget(this);
    m_ListWidget->addItem("好友");
    m_ListWidget->addItem("文件");

    m_pFriend = new Friend;
    m_pFile = new DealFile;

    m_pSW = new QStackedWidget;
    m_pSW->addWidget(m_pFriend);
    m_pSW->addWidget(m_pFile);

    QHBoxLayout *pMain = new QHBoxLayout;
    pMain->addWidget(m_ListWidget);
    pMain->addWidget(m_pSW);

    setLayout(pMain);

    connect(m_ListWidget, SIGNAL(currentRowChanged(int)), m_pSW, SLOT(setCurrentIndex(int)));

}

OpenWidget &OpenWidget::getInstance()
{
    static OpenWidget instance;
    return instance;
}

Friend *OpenWidget::getPFriend() const
{
    return m_pFriend;

}

void OpenWidget::setUserLabel(const char *name)
{
    m_pUserLabel->setText(name);

}

DealFile *OpenWidget::getDealFile() const
{
    return m_pFile;
}
