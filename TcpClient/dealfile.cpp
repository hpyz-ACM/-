#include "dealfile.h"
#include "tcpclient.h"
#include <QFileDialog>

DealFile::DealFile(QWidget *parent)
    : QWidget{parent}
{

    m_strEnterDir.clear();
    m_strUploadFilePath.clear();

    m_pTimer = new QTimer;
    m_downloadFile = new TransFile;
    m_downloadFile->bTransform = false;

    m_pFileList = new QListWidget;
    m_pReturnpb = new QPushButton("返回");   //返回
    m_pCreateDirpb = new QPushButton("创建文件夹");   //创建文件夹
    m_pDeleteDirpb = new QPushButton("删除文件夹");   //删除文件夹
    m_pRenameDirpb = new QPushButton("重命名文件夹");    //重命名文件夹
    m_pRefreshDirpb = new QPushButton("刷新文件夹");    //刷新文件夹

    QVBoxLayout *pDirList = new QVBoxLayout;
    pDirList->addWidget(m_pReturnpb);
    pDirList->addWidget(m_pCreateDirpb);
    pDirList->addWidget(m_pDeleteDirpb);
    pDirList->addWidget(m_pRenameDirpb);
    pDirList->addWidget(m_pRefreshDirpb);

    m_pUploadFilepb = new QPushButton("上传文件");    //上传文件
    m_pDeleteFilepb = new QPushButton("删除文件");    //删除文件
    m_pDownloadFilepb = new QPushButton("下载文件");    //下载文件
    m_pShareFilepb = new QPushButton("分享文件");    //分享文件

    QVBoxLayout *pFileList = new QVBoxLayout;
    pFileList->addWidget(m_pUploadFilepb);
    pFileList->addWidget(m_pDeleteFilepb);
    pFileList->addWidget(m_pDownloadFilepb);
    pFileList->addWidget(m_pShareFilepb);

    QHBoxLayout *pMain = new QHBoxLayout;
    pMain->addWidget(m_pFileList);
    pMain->addLayout(pDirList);
    pMain->addLayout(pFileList);


    setLayout(pMain);

    connect(m_pCreateDirpb, SIGNAL(clicked(bool)), this, SLOT(createDir()));
    connect(m_pDeleteDirpb, SIGNAL(clicked(bool)), this, SLOT(deleteDir()));
    connect(m_pRefreshDirpb, SIGNAL(clicked(bool)), this, SLOT(refreshDir()));
    connect(m_pRenameDirpb, SIGNAL(clicked(bool)), this, SLOT(renameDir()));
    connect(m_pFileList, SIGNAL(doubleClicked(QModelIndex)), this, SLOT(enterDir(QModelIndex)));
    connect(m_pReturnpb, SIGNAL(clicked(bool)), this, SLOT(returnPre()));
    connect(m_pUploadFilepb, SIGNAL(clicked(bool)), this, SLOT(uploadFile()));
    connect(m_pTimer, SIGNAL(timeout()), this, SLOT(uploadFileData()));   // 时间间隔之后再上传文件，防止粘包
    connect(m_pDeleteFilepb, SIGNAL(clicked(bool)), this, SLOT(deleteFile()));
    connect(m_pDownloadFilepb, SIGNAL(clicked(bool)), this, SLOT(downloadFile()));
    connect(m_pShareFilepb, SIGNAL(clicked(bool)), this, SLOT(shareFile()));


}

void DealFile::updateFielList(const PDU *pdu)
{
    if(pdu == nullptr)
    {
        return ;
    }
    FileInfo *pFileInfo = nullptr;
    int iCount = pdu->caMsgLen / sizeof(FileInfo);
    m_pFileList->clear();   //清除原有数据
    // qDebug() << iCount;
    for(int i = 0; i < iCount; i++)
    {
        pFileInfo = (FileInfo*)(pdu->caMsg) + i;
        if(strcmp(pFileInfo -> caName, ".") == 0 || strcmp(pFileInfo -> caName, "..") == 0)
        {   // 不显示 "." ".." 文件夹
            continue;
        }

        // qDebug() << pFileInfo->caName << pFileInfo->FileType;
        QListWidgetItem *pItem = new QListWidgetItem;

        if(pFileInfo->FileType == 0) // 根据文件类型设置图标
        {
            pItem->setIcon(QIcon(QPixmap(":/icon/dir.jpeg")));
        }
        else
        {
            pItem->setIcon(QIcon(QPixmap(":/icon/file.jpeg")));
        }
        pItem->setText(pFileInfo->caName);
        m_pFileList->addItem(pItem);
    }
}

void DealFile::clearEnterDir()
{
    m_strEnterDir.clear();
}

QString DealFile::enterDir()
{
    return m_strEnterDir;
}

QString DealFile::getStrSharedFileName() const
{
    return m_strSharedFileName;
}

QString DealFile::getStrSharedFilePath() const
{
    return m_strSharedFilePath;
}

void DealFile::createDir()
{
    // QString strDirName = QInputDialog::getText(this, "新建文件夹", "文件夹名："); // 获得文件夹名
    // QString strCurPath = TcpClient::getInstance().getCurPath();

    // if(!strDirName.isEmpty())
    // {
    //     PDU *pdu = mkPDU(strCurPath.size() + 1);
    //     pdu -> caMsgType = ENUM_MSG_TYPE_CREATE_DIR_REQUEST;
    //     strncpy(pdu -> caData, strDirName.toStdString().c_str(), strDirName.size());
    //     memcpy((char*)pdu ->caMsg, strCurPath.toStdString().c_str(), strCurPath.size());
    //     TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu -> allPDULen);
    //     free(pdu);
    //     pdu = NULL;
    // }
    QString strNewDir = QInputDialog::getText(this, "新建文件夹", "文件夹名字");
    if(!strNewDir.isEmpty())
    {
        if(strNewDir.size() > 32)
        {
            QMessageBox::warning(this, "新建文件夹", "新文件夹名字不能超过32个字符！");
        }
        else
        {
            qDebug() << "1";
            QString strName = TcpClient::getInstance().getLoginName();  //新建的文件夹名
            QString strCurrentPath = TcpClient::getInstance().getCurPath(); //当前路径
            PDU *pdu = mkPDU(strCurrentPath.size() + 1);
            pdu->caMsgType = ENUM_MSG_TYPE_CREATE_DIR_REQUEST;  //设置消息类型
            strncpy(pdu->caData, strName.toStdString().c_str(), strName.size());
            strncpy(pdu->caData+32, strNewDir.toStdString().c_str(), strNewDir.size());
            memcpy(pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());
            qDebug() << strNewDir;
            qDebug() << strName;

            TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
            free(pdu);
            pdu = nullptr;
        }
    }
    else
    {
        QMessageBox::warning(this, "新建文件夹", "新文件夹名字不能为空！");
    }

}

void DealFile::deleteDir()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    QListWidgetItem *pItem = m_pFileList->currentItem();
    if(pItem == nullptr)
    {
        QMessageBox::warning(this, "删除文件夹", "请选择要删除的文件夹");
    }
    else
    {
        QString strDeteleDir = pItem->text();   //删除的文件夹名
        PDU *pdu = mkPDU(strCurrentPath.size() + 1);
        pdu->caMsgType = ENUM_MSG_TYPE_DELETE_DIR_REQUEST;  //设置消息类型
        strncpy(pdu->caData, strDeteleDir.toStdString().c_str(), strDeteleDir.size());
        memcpy(pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());

        TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
        free(pdu);
        pdu = nullptr;
    }

}

void DealFile::refreshDir()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    qDebug() << strCurrentPath;
    PDU *pdu = mkPDU(strCurrentPath.size() + 1);
    pdu->caMsgType = ENUM_MSG_TYPE_REFRESH_DIR_REQUEST;
    strncpy((char*)(pdu->caMsg), strCurrentPath.toStdString().c_str(), strCurrentPath.size());

    //传送数据至服务器端处理操作
    TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
    free(pdu);
    pdu = nullptr;
}

void DealFile::renameDir()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    QListWidgetItem *pItem = m_pFileList->currentItem();
    if(pItem == nullptr)
    {
        QMessageBox::warning(this, "重命名文件夹", "请选择要重命名的文件夹");
    }
    else
    {
        QString strOldName = pItem->text();
        QString strNewName = QInputDialog::getText(this, "重命名文件夹", "请输入新的文件夹名");
        if(!strNewName.isEmpty())
        {
            PDU *pdu = mkPDU(strCurrentPath.size() + 1);
            pdu->caMsgType = ENUM_MSG_TYPE_RENAME_DIR_REQUEST;
            strncpy(pdu->caData, strOldName.toStdString().c_str(), strOldName.size());
            strncpy(pdu->caData+32, strNewName.toStdString().c_str(), strNewName.size());
            memcpy(pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());
            qDebug() <<strCurrentPath;

            //传送数据至服务器端处理操作
            TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
            free(pdu);
            pdu = nullptr;
        }
        else
        {
            QMessageBox::warning(this, "重命名文件夹", "新文件夹名不能为空！");
        }
    }
}

void DealFile::enterDir(const QModelIndex &index)
{
    QString strDirName = index.data().toString();
    qDebug() << strDirName;
    m_strEnterDir = strDirName;
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    qDebug() << strCurrentPath << "1";
    PDU *pdu = mkPDU(strCurrentPath.size() + 1);
    pdu->caMsgType = ENUM_MSG_TYPE_ENTER_DIR_REQUEST;
    strncpy(pdu->caData, strDirName.toStdString().c_str(), strDirName.size());
    memcpy(pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());


    //传送数据至服务器端处理操作
    TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
    free(pdu);
    pdu = nullptr;

}

void DealFile::returnPre()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    QString strRootPath = TcpClient::getInstance().getStrRootPath();
    qDebug() << strRootPath;
    qDebug() << strCurrentPath;

    if(strCurrentPath == strRootPath)
    {
        QMessageBox::warning(this, "返回上一目录", "已经是根目录！");
        return ;
    }
    else
    {
        int index = strCurrentPath.lastIndexOf("/");
        strCurrentPath = strCurrentPath.remove(index, strCurrentPath.size() - index);
        qDebug() << "返回到" << strCurrentPath;
        TcpClient::getInstance().setStrCurPath(strCurrentPath);

        clearEnterDir();

        refreshDir();
    }


}

void DealFile::uploadFile()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    m_strUploadFilePath = QFileDialog::getOpenFileName();
    qDebug() << m_strUploadFilePath;

    if(m_strUploadFilePath.isEmpty())
    {
        QMessageBox::warning(this, "上传文件", "请选择需要上传的文件！");
        return ;
    }
    // 获取上传文件的名字作为远程服务器新建文件的名字
    int index = m_strUploadFilePath.lastIndexOf('/');
    QString strFileName = m_strUploadFilePath.right(m_strUploadFilePath.size() - index - 1);
    qDebug() << strFileName;

    // 获得文件大小
    QFile file(m_strUploadFilePath);
    qint64 fileSize = file.size(); // 获得文件大小

    qDebug() << "上传文件：" << strFileName << " " << fileSize;
    PDU* pdu = mkPDU(strCurrentPath.size() + 1);
    pdu -> caMsgType = ENUM_MSG_TYPE_UPLOAD_FILE_REQUEST;
    memcpy(pdu -> caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());
    sprintf(pdu -> caData, "%s %lld", strFileName.toStdString().c_str(), fileSize);

    //传送数据至服务器端处理操作
    TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
    free(pdu);
    pdu = nullptr;

    m_pTimer->start(1000);
}

void DealFile::uploadFileData()
{
    m_pTimer->stop(); // 关闭定时器，不然定时器会重新计时

    QFile file(m_strUploadFilePath);
    if(!file.open(QIODevice::ReadOnly)) // 只读形式打开文件
    {
        // 打开失败
        QMessageBox::warning(this, "打开文件", "打开文件失败！");
    }
    // 二进制形式传输文件
    char *pBuffer = new char[4096]; // 4096个字节读写效率更高
    qint64 ret = 0;         // 实际读取文件内容大小

    while(true)
    {
        ret = file.read(pBuffer, 4096); // 读数据，返回值是实际读取数据大小
        if (ret > 0 && ret <= 4096)
        {
            TcpClient::getInstance().getTcpSocket().write(pBuffer, ret);
        }
        else if (ret == 0)
        { // 发送完成
            break;
        }
        else
        {
            QMessageBox::warning(this, "上传文件", "上传失败！");
            break;
        }
    }
    file.close();
    delete [] pBuffer;
    pBuffer = nullptr;
    m_strUploadFilePath.clear(); // 清除上传文件夹名，以免影响之后上传操作
}

void DealFile::deleteFile()
{
    QString strCurrentPath = TcpClient::getInstance().getCurPath();
    QListWidgetItem *pItem = m_pFileList->currentItem();
    if(pItem == nullptr)
    {
        QMessageBox::warning(this, "删除文件", "请选择要删除的文件");
    }
    else
    {
        QString strDeteleFile = pItem->text();   //删除的文件名
        PDU *pdu = mkPDU(strCurrentPath.size() + 1);
        pdu->caMsgType = ENUM_MSG_TYPE_DELETE_FILE_REQUEST;  //设置消息类型
        strncpy(pdu->caData, strDeteleFile.toStdString().c_str(), strDeteleFile.size());
        memcpy(pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());

        TcpClient::getInstance().getTcpSocket().write((char *)pdu, pdu->allPDULen); //在本身的网络连接上进行操作
        free(pdu);
        pdu = nullptr;
    }

}

void DealFile::downloadFile()
{

    QListWidgetItem *pItem = m_pFileList->currentItem(); // 选择要下载的文件
    if(pItem == nullptr)
    {
        QMessageBox::warning(this, "下载文件", "请选择要下载的文件！");
        return ;
    }
    // 获取保存的位置
    QString strSaveFilePath = QFileDialog::getSaveFileName();
    if(strSaveFilePath.isEmpty())
    {
        QMessageBox::warning(this, "下载文件", "请指定下载文件的位置！");
        m_downloadFile->file.setFileName(""); // 清空
        return ;
    }

    m_downloadFile->file.setFileName(strSaveFilePath);

    QString strCurrentPath = TcpClient::getInstance().getCurPath(); // 当前路径
    QString strFileName = pItem->text().split('\t')[0]; // 获取文件名
    PDU *pdu = mkPDU(strCurrentPath.size() + 1);
    pdu->caMsgType = ENUM_MSG_TYPE_DOWNLOAD_FILE_REQUEST;
    memcpy((char*)pdu->caMsg, strCurrentPath.toStdString().c_str(), strCurrentPath.size());
    strncpy(pdu->caData, strFileName.toStdString().c_str(), strFileName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->allPDULen);
    qDebug() << "下载文件：" << pdu->caData;

    free(pdu);
    pdu = NULL;
}

TransFile *DealFile::getDownloadFileInfo()
{
    return m_downloadFile;
}

void DealFile::shareFile()
{

}
