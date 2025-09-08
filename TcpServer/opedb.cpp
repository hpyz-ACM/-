//进行数据库处理操作
#include "opedb.h"
#include <QMessageBox>
#include <QDebug>

opeDB::opeDB(QObject *parent)
    : QObject{parent}
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
}

opeDB &opeDB::getInstance()
{
    static opeDB instance;
    return instance;
}

void opeDB::init()
{
    m_db.setHostName("localhost");
    m_db.setDatabaseName("D:\\C++\\Qt\\TcpServer\\cloud.db");
    if(m_db.open())
    {
        QSqlQuery query;
        query.exec("select * from usrInfo");
        while (query.next()) {
            QString data = QString("%1,%2,%3").arg(query.value(0).toString()).arg(query.value(1).toString()).arg(query.value(2).toString());
            qDebug() << data;
        }
    }
    else
    {
        QMessageBox::critical(NULL, "打开数据库", "数据库打开失败");
    }
}

opeDB::~opeDB()
{
    m_db.close();
}

bool opeDB::handleRegist(const char *name, const char *pwd)
{
    if(name == nullptr || pwd == nullptr)
    {
        qDebug() << "name | pwd is nullptr";
        return false;
    }
    QString data = QString("insert into usrInfo(name, pwd) values(\'%1\',\'%2\')").arg(name).arg(pwd); //编写数据库语句
    qDebug() << data;
    QSqlQuery query;
    return query.exec(data);
}

bool opeDB::handleLogin(const char *name, const char *pwd)
{
    if(name == nullptr || pwd == nullptr)
    {
        qDebug() << "name | pwd is nullptr";
        return false;
    }
    QString data = QString("select * from usrInfo where name=\'%1\' and pwd=\'%2\' and online=0").arg(name).arg(pwd); //编写数据库语句
    qDebug() << data;
    QSqlQuery query;
    query.exec(data);
    if(query.next())
    {
        QString data = QString("update usrInfo set online=1 where name=\'%1\' and pwd=\'%2\'").arg(name).arg(pwd); //编写数据库语句
        qDebug() << data;
        QSqlQuery query;
        query.exec(data);
        return true;
    }
    else
    {
        return false;
    }
}

void opeDB::handleOffline(const char *name)
{
    if(name == nullptr)
    {
        qDebug() << "name is nullptr";
        return ;
    }
    QString data = QString("update usrInfo set online=0 where name=\'%1\'").arg(name); //编写数据库语句
    qDebug() << data;
    QSqlQuery query;
    query.exec(data);
}

QStringList opeDB::handleOnlineUsers()
{
    QString strQuery = QString("select name from usrInfo where online = 1 ");
    QSqlQuery query;
    QStringList result;
    result.clear(); // 清除内容

    query.exec(strQuery); // 执行语句！  这里忘记一次导致未返回数据
    while(query.next())
    {
        result.append(query.value(0).toString());
        qDebug() << result;
    }

    return result; // 返回查询到所有在线用户的姓名
}

int opeDB::handleSearchUser(const char *name)
{
    if(name == nullptr)
    {
        return 2;
    }
    QString strQuery = QString("select online from usrInfo where name = \'%1\' ").arg(name);
    QSqlQuery query;

    query.exec(strQuery);
    if(query.next())
    {
        return query.value(0).toInt(); // 存在并在线返回1，存在不在线返回0
    }
    else
    {
        return 2; // 不存在该用户
    }
}

// 0对方存在不在线，1对方存在在线，2不存在，3已是好友，4请求错误
int opeDB::handleAddFriend(const char *addedName, const char *sourceName)
{
    if(addedName == nullptr || sourceName == nullptr)
    {
        return 4; // 请求错误
    }
    QString strQuery = QString("select * from friendInfo "
                               "where (id = (select id from usrInfo where name = \'%1\') and "
                               "friendId = (select id from usrInfo where name = \'%2\')) or "  // 好友是双向的，数据库只存了单向，注意是or关系
                               "(id = (select id from usrInfo where name = \'%3\') and "
                               "friendId = (select id from usrInfo where name = \'%4\'))")
                           .arg(sourceName).arg(addedName).arg(addedName).arg(sourceName);
    qDebug() << strQuery;
    QSqlQuery query;
    query.exec(strQuery);
    if(query.next())
    {
        return 3; // 双方已经是好友
    }
    else // 不是好友
    {
        return handleSearchUser(addedName); // 查询对方，存在并在线返回1，存在不在线返回0，不存在该用户返回2
    }
}

bool opeDB::handleAddFriendAgree(const char *addedName, const char *sourceName)
{
    if(addedName == nullptr || sourceName == nullptr)
    {
        qDebug() << "handleAddFriendAgree: name is NULL";
        return false;
    }

    int sourceUserId = -1, addedUserId = -1;
    // 查找用户对应id
    addedUserId = getIdByUserName(addedName);
    sourceUserId = getIdByUserName(sourceName);

    QString strQuery = QString("insert into friendInfo values(%1, %2) ").arg(sourceUserId).arg(addedUserId);
    QSqlQuery query;

    qDebug() << "handleAddFriendAgree " << strQuery;

    return query.exec(strQuery);
}

int opeDB::getIdByUserName(const char *name)
{
    if(name == nullptr)
    {
        return -1;
    }
    QString strQuery = QString("select id from usrInfo where name = \'%1\' ").arg(name);
    QSqlQuery query;

    query.exec(strQuery);
    if(query.next())
    {
        return query.value(0).toInt();
    }
    else
    {
        return -1; // 不存在该用户
    }
}

QStringList opeDB::handleFlushFriend(const char *name)
{
    QStringList strFriendList;
    strFriendList.clear(); // 清除内容

    if (name == nullptr)
    {
        return strFriendList;
    }

    // 获取请求方name对应的id
    QString strQuery = QString("select id from usrInfo where name = \'%1\' and online = 1 ").arg(name);
    QSqlQuery query;
    int iId = -1; // 请求方name对应的id
    query.exec(strQuery);
    if (query.next())
    {
        iId = query.value(0).toInt();
    }

    // 查询好友信息表与用户信息表获取好友列表
    strQuery = QString("select name, online from usrInfo "
                       "where id in "
                       "((select friendId from friendinfo "
                       "where id = %1) "
                       "union "
                       "(select id from friendinfo "
                       "where friendId = %2))").arg(iId).arg(iId);
    query.exec(strQuery);
    while(query.next())
    {
        char friName[32];
        char friOnline[4];
        strncpy(friName, query.value(0).toString().toStdString().c_str(), 32);
        strncpy(friOnline, query.value(1).toString().toStdString().c_str(), 4);
        strFriendList.append(friName);
        strFriendList.append(friOnline);
        // qDebug() << "好友信息 " << friName << " " << friOnline;
        // qDebug() << strFriendList;
    }

    return strFriendList; // 返回查询到所有在线用户的姓名
}

bool opeDB::handleDeleteFriend(const char *deletedName, const char *sourceName)
{
    if(deletedName == nullptr || sourceName == nullptr)
    {
        return false;
    }

    // 先查出来deletedName和sourceName对应的id
    int iDelId = -1;
    int iSouId = -1;
    QString strQuery = QString("select id from usrInfo where name in (\'%1\', \'%2\') ").arg(deletedName).arg(sourceName);
    QSqlQuery query;

    query.exec(strQuery);
    if(query.next())
    {
        iDelId = query.value(0).toInt();
    }
    if(query.next())
    {
        iSouId = query.value(0).toInt();
    }

    // 删除好友信息表中两个id之间的好友关系
    strQuery = QString("delete from friendInfo where id in (\'%1\', \'%2\') and friendId in (\'%3\', \'%4\') ")
                   .arg(iDelId).arg(iSouId).arg(iDelId).arg(iSouId);

    return query.exec(strQuery);
}


