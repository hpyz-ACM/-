#ifndef OPEDB_H
#define OPEDB_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>

class opeDB : public QObject
{
    Q_OBJECT
public:
    explicit opeDB(QObject *parent = nullptr);
    static opeDB& getInstance();
    void init();
    ~opeDB();

    bool handleRegist(const char *name, const char *pwd);    //处理注册操作
    bool handleLogin(const char *name, const char *pwd);    //处理登录操作
    void handleOffline(const char *name);
    QStringList handleOnlineUsers();                      // 处理查询所有在线用户
    int handleSearchUser(const char *name);               // 处理查找用户，0存在不在线，1存在并在线，2不存在
    int handleAddFriend(const char *addedName, const char *sourceName);       // 处理添加好友
    bool handleAddFriendAgree(const char *addedName, const char *sourceName); // 处理同意好友申请
    int getIdByUserName(const char *name);                // 根据用户名获取用户id
    QStringList handleFlushFriend(const char *name); // 处理刷新好友列表
    bool handleDeleteFriend(const char *deletedName, const char *sourceName); // 处理删除好友


private:
    QSqlDatabase m_db;

signals:

public slots:


};

#endif // OPEDB_H
