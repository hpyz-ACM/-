#ifndef DEALFILE_H
#define DEALFILE_H

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QTimer>
#include "protocol.h"
#include "sharefile.h"

class DealFile : public QWidget
{
    Q_OBJECT
public:
    explicit DealFile(QWidget *parent = nullptr);
    void updateFielList(const PDU* pdu);    //更新窗口显示的文件列表
    void clearEnterDir();
    QString enterDir();

    QString getStrSharedFilePath() const;
    QString getStrSharedFileName() const;


signals:

public slots:
    void createDir();
    void deleteDir();
    void refreshDir();
    void renameDir();
    void enterDir(const QModelIndex &index);
    void returnPre();
    void uploadFile();  // 上传文件请求
    void uploadFileData(); // 上传文件实际数据
    void deleteFile();
    void downloadFile(); // 下载文件请求
    TransFile* getDownloadFileInfo(); // 获取m_downloadFile
    void shareFile(); // 分享文件

private:
    QListWidget *m_pFileList;
    QPushButton *m_pReturnpb;   //返回
    QPushButton *m_pCreateDirpb;   //创建文件夹
    QPushButton *m_pDeleteDirpb;   //删除文件夹
    QPushButton *m_pRenameDirpb;    //重命名文件夹
    QPushButton *m_pRefreshDirpb;    //刷新文件夹
    QPushButton *m_pUploadFilepb;    //上传文件
    QPushButton *m_pDeleteFilepb;    //删除文件
    QPushButton *m_pDownloadFilepb;    //下载文件
    QPushButton *m_pShareFilepb;    //分享文件

    QString m_strEnterDir;
    QString m_strUploadFilePath;    // 上传文件的文件路径
    QString m_strSaveFilePath;
    QTimer *m_pTimer;   // 定时器，为了间隔开文件上传时间

    TransFile *m_downloadFile;      // 下载文件属性

    QString m_strSharedFilePath;    // 要分享文件的路径
    QString m_strSharedFileName;    // 要分享的文件名
    ShareFile *m_pSharedFileFLW; // 分享文件好友列表

};

#endif // DEALFILE_H
