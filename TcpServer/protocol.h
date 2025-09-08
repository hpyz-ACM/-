#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <QFile>

typedef unsigned int uint;

#define REGIST_OK "regist ok"
#define REGIST_FAILED "regist failed"

#define LOGIN_OK "login ok"
#define LOGIN_FAILED "login failed"

#define LOGOUT_OK "logout ok"
#define LOGOUT_FAILED "logout failed"

// 好友操作
#define SEARCH_USER_OK "search user ok"                  // 查找
#define SEARCH_USER_OFFLINE "user offline"
#define SEARCH_USER_EMPTY "no such people"

#define ADD_FRIEND_OK "add friend ok"                    // 添加好友 1对方存在在线，0对方存在不在线，2不存在，3已是好友，4请求错误
#define ADD_FRIEND_OFFLINE "added friend offline"
#define ADD_FRIEND_EMPTY "no such people"
#define ADD_FRIEND_EXIST "added friend already exist"

#define DEL_FRIEND_OK "delete friend ok"                 // 删除好友
#define DEL_FRIEND_FAILED "delete friend failed"

#define PRIVATE_CHAT_OFFLINE "the friend offline"        // 私聊好友

// 文件操作
#define DIR_NO_EXIST "current dir not exist"

#define CREATE_DIR_OK "create dir ok"
#define DIR_EXIST "dir name exist"

#define DELETE_DIR_OK "delete dir ok"
#define DELETE_DIR_FAILURED "delete dir failured"

#define RENAME_DIR_OK "rename dir ok"
#define RENAME_DIR_FAILURED "rename dir failured"

#define ENTER_DIR_FAILURED "enter dir failured"

#define UPLOAD_FILE_OK "upload file ok"
#define UPLOAD_FILE_START "upload file start"
#define UPLOAD_FILE_FAILURED "upload file failured"

#define DELETE_FILE_OK "delete file ok"
#define DELETE_FILE_FAILURED "delete file failured"

#define DOWNLOAD_FILE_OK "download file ok"
#define DOWNLOAD_FILE_START "download file start"
#define DOWNLOAD_FILE_FAILURED "download file failured"

#define UNKNOWN_ERROR "unknown error"                    // 通用未知错误

enum ENUM_MSG_TYPE
{
    ENUM_MSG_TYPE_MIN = 0,
    ENUM_MSG_TYPE_REGIST_REQUEST,   //注册请求
    ENUM_MSG_TYPE_REGIST_RESPOND,   //注册回复

    ENUM_MSG_TYPE_LOGIN_REQUEST,   //登录请求
    ENUM_MSG_TYPE_LOGIN_RESPOND,   //登录回复

    ENUM_MSG_TYPE_LOGOUT_REQUEST,   //注销请求
    ENUM_MSG_TYPE_LOGOUT_RESPOND,   //注销回复

    // 好友操作
    ENUM_MSG_TYPE_ONLINE_USERS_REQUEST, // 所有在线用户请求
    ENUM_MSG_TYPE_ONLINE_USERS_RESPOND, // 所有在线用户响应

    ENUM_MSG_TYPE_SEARCH_USER_REQUEST,  // 查找用户请求
    ENUM_MSG_TYPE_SEARCH_USER_RESPOND,  // 查找用户响应

    ENUM_MSG_TYPE_ADD_FRIEND_REQUEST,   // 添加好友请求
    ENUM_MSG_TYPE_ADD_FRIEND_RESPOND,   // 添加好友响应

    ENUM_MSG_TYPE_ADD_FRIEND_AGREE,     // 被添加好友消息回复同意
    ENUM_MSG_TYPE_ADD_FRIEND_REJECT,    // 被添加好友消息回复拒绝

    ENUM_MSG_TYPE_FLSUH_FRIEND_REQUEST, // 刷新好友请求
    ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND, // 刷新好友响应

    ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST, // 删除好友请求
    ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND, // 删除好友响应

    ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST, // 私聊请求
    ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND, // 私聊回复

    ENUM_MSG_TYPE_GROUP_CHAT_REQUEST, // 群聊请求
    ENUM_MSG_TYPE_GROUP_CHAT_RESPOND, // 群聊回复

    // 文件操作
    ENUM_MSG_TYPE_CREATE_DIR_REQUEST,   //创建文件夹请求
    ENUM_MSG_TYPE_CREATE_DIR_RESPOND,   //创建文件夹回复

    ENUM_MSG_TYPE_DELETE_DIR_REQUEST,   //删除文件夹请求
    ENUM_MSG_TYPE_DELETE_DIR_RESPOND,   //删除文件夹回复

    ENUM_MSG_TYPE_REFRESH_DIR_REQUEST,   //刷新文件夹请求
    ENUM_MSG_TYPE_REFRESH_DIR_RESPOND,   //刷新文件夹回复

    ENUM_MSG_TYPE_RENAME_DIR_REQUEST,   //重命名文件夹请求
    ENUM_MSG_TYPE_RENAME_DIR_RESPOND,   //重命名文件夹回复

    ENUM_MSG_TYPE_ENTER_DIR_REQUEST,   //进入文件夹请求
    ENUM_MSG_TYPE_ENTER_DIR_RESPOND,   //进入文件夹回复

    ENUM_MSG_TYPE_UPLOAD_FILE_REQUEST,   //上传文件请求
    ENUM_MSG_TYPE_UPLOAD_FILE_RESPOND,   //上传文件回复

    ENUM_MSG_TYPE_DOWNLOAD_FILE_REQUEST,   //下载文件请求
    ENUM_MSG_TYPE_DOWNLOAD_FILE_RESPOND,   //下载文件回复

    ENUM_MSG_TYPE_DELETE_FILE_REQUEST,   //删除文件请求
    ENUM_MSG_TYPE_DELETE_FILE_RESPOND,   //删除文件回复

    ENUM_MSG_TYPE_SHARE_FILE_REQUEST,   //分享文件请求
    ENUM_MSG_TYPE_SHARE_FILE_RESPOND,   //分享文件回复

    ENUM_MSG_TYPE_MAX = 0X00ffffff
};

//协议数据的单元格式
struct PDU
{
    uint allPDULen;  //总协议数据单元大小
    uint caMsgType; //消息类型
    char caData[64];
    uint caMsgLen;  //实际消息长度
    int caMsg[];    //实际消息
};

struct FileInfo
{
    char caName[32];    //文件名字
    int FileType;   //文件类型
};

// 传输文件信息
struct TransFile
{
    QFile file; // 上传的文件
    qint64 iTotalSize; // 文件总大小
    qint64 iReceivedSize; // 已接收大小
    bool bTransform; // 是否正在传输文件
};


PDU *mkPDU(uint caMsgLen);

#endif // PROTOCOL_H
