#include "operatedb.h"
#include "secure.h"
#include "dbpool.h"
#include <QSqlError>
#include <QDebug>
#include <QSqlQuery>

// 定长缓冲区转 QString：遇到 '\0' 或到达 max 即停止
static QString fixedStr(const char *p, int max)
{
    if (!p) return QString();
    int n = 0;
    while (n < max && p[n] != '\0') ++n;
    return QString::fromUtf8(p, n);
}

OperateDB &OperateDB::getInstance()
{
    static OperateDB instance;
    return instance;
}

void OperateDB::connect()
{
    // 生产环境应把账号密码移到配置文件/环境变量，不要硬编码。
    // 初始化连接池参数；真正连接在每个线程首次取连接时按需建立。
    DbPool::instance().init("localhost", 3306, "root", "123456", "mydb2509");
    qDebug() << "数据库连接池已初始化（按需按线程建立连接）";
}

OperateDB::~OperateDB()
{
    // 连接由 DbPool 按线程持有，生命周期随连接池单例
}

// caPwdHash: 客户端传来的 SHA256(pwd)，固定 32 字节
bool OperateDB::handleRegist(char *caName, const char *caPwdHash)
{
    if(caName == NULL || caPwdHash == NULL){
        return false;
    }
    QString name = fixedStr(caName, 32);
    QByteArray clientHash(caPwdHash, 32);

    QSqlQuery q(DbPool::instance().connection());
    // 参数化查询，杜绝 SQL 注入
    q.prepare("select id from user_info where name = ?");
    q.addBindValue(name);
    if(!q.exec() || q.next()){
        return false; // 用户已存在
    }

    QByteArray salt = Secure::randomHex(16);                 // 随机盐
    QByteArray stored = Secure::serverPwdHash(clientHash, salt); // 加盐二次哈希
    q.prepare("insert into user_info(name,pwd,salt) values(?,?,?)");
    q.addBindValue(name);
    q.addBindValue(QString::fromLatin1(stored));
    q.addBindValue(QString::fromLatin1(salt));
    return q.exec();
}

// caPwdHash: 客户端传来的 SHA256(pwd)，固定 32 字节
bool OperateDB::handleLogin(char *caName, const char *caPwdHash)
{
    if(caName == NULL || caPwdHash == NULL){
        return false;
    }
    QString name = fixedStr(caName, 32);
    QByteArray clientHash(caPwdHash, 32);

    QSqlQuery q(DbPool::instance().connection());
    q.prepare("select pwd,salt from user_info where name = ?");
    q.addBindValue(name);
    if(!q.exec() || !q.next()){
        return false;
    }
    QByteArray stored = q.value(0).toByteArray();
    QByteArray salt = q.value(1).toByteArray();
    if(salt.isEmpty()){
        // 旧明文数据：不再支持，需重新注册（见报告中的迁移脚本）
        qWarning() << "用户" << name << "仍为旧明文密码，请重新注册";
        return false;
    }
    if(Secure::serverPwdHash(clientHash, salt) != stored){
        return false;
    }
    q.prepare("update user_info set online = 1 where name = ?");
    q.addBindValue(name);
    return q.exec();
}

void OperateDB::handleOffline(const char *caName)
{
    if(caName == NULL){
        return;
    }
    QSqlQuery q(DbPool::instance().connection());
    q.prepare("update user_info set online = 0 where name = ?");
    q.addBindValue(fixedStr(caName, 32));
    q.exec();
}

int OperateDB::handleFindUser(const char *caName)
{
    if(caName == NULL){
        return -2;
    }
    QSqlQuery q(DbPool::instance().connection());
    q.prepare("select online from user_info where name = ?");
    q.addBindValue(fixedStr(caName, 32));
    if(q.exec() && q.next()){
        return q.value(0).toInt();
    }
    return -1;
}

QStringList OperateDB::handleOnlineUser()
{
    QSqlQuery q(DbPool::instance().connection());
    q.exec("select name from user_info where online = 1");
    QStringList result;
    while(q.next()){
        result.append(q.value(0).toString());
    }
    return result;
}

int OperateDB::handleAdjudgeAddFriend(const char *caCurName, const char *caTarName)
{
    if(caCurName == NULL || caTarName == NULL){
        return -1;
    }
    QString cur = fixedStr(caCurName, 32);
    QString tar = fixedStr(caTarName, 32);

    QSqlQuery q(DbPool::instance().connection());
    q.prepare(R"(
              select * from friend where
              ( user_id=(select id from user_info where name=?)
                and friend_id=(select id from user_info where name=?) )
              or
              ( user_id=(select id from user_info where name=?)
                and friend_id=(select id from user_info where name=?) )
              )");
    q.addBindValue(cur);
    q.addBindValue(tar);
    q.addBindValue(tar);
    q.addBindValue(cur);
    if(q.exec() && q.next()){
        return -2; // 已经是好友
    }
    q.prepare("select online from user_info where name = ?");
    q.addBindValue(tar);
    if(q.exec() && q.next()){
        return q.value(0).toInt();
    }
    return 1;
}

bool OperateDB::handleAgreeAddFriend(const char *caCurName, const char *caTarName)
{
    if(caCurName == NULL || caTarName == NULL){
        return false;
    }
    QSqlQuery q(DbPool::instance().connection());
    q.prepare(R"(
              insert into friend(user_id,friend_id)
              select u1.id,u2.id from user_info u1, user_info u2
              where u1.name = ? and u2.name = ?
              )");
    q.addBindValue(fixedStr(caCurName, 32));
    q.addBindValue(fixedStr(caTarName, 32));
    return q.exec();
}

QStringList OperateDB::handleUpdateFriend(const char *caName)
{
    QStringList result;
    if(caName == NULL){
        return result;
    }
    QString name = fixedStr(caName, 32);
    QSqlQuery q(DbPool::instance().connection());
    q.prepare(R"(select name from user_info
              where online = 1 and id in (
              select user_id from friend where friend_id = (select id from user_info where name = ?)
              union
              select friend_id from friend where user_id = (select id from user_info where name = ?)
              ))");
    q.addBindValue(name);
    q.addBindValue(name);
    if(q.exec()){
        while(q.next()){
            result.append(q.value(0).toString());
        }
    }
    return result;
}

bool OperateDB::handleDeleteFriend(const char *caCurName, const char *caTarName)
{
    if(caCurName == NULL || caTarName == NULL){
        return false;
    }
    QString cur = fixedStr(caCurName, 32);
    QString tar = fixedStr(caTarName, 32);
    QSqlQuery q(DbPool::instance().connection());
    q.prepare(R"(
              delete from friend where
              ( user_id = (select id from user_info where name = ?)
                and friend_id = (select id from user_info where name = ?) )
              or
              ( user_id = (select id from user_info where name = ?)
                and friend_id = (select id from user_info where name = ?) )
              )");
    q.addBindValue(cur);
    q.addBindValue(tar);
    q.addBindValue(tar);
    q.addBindValue(cur);
    return q.exec();
}

OperateDB::OperateDB(QObject *parent) : QObject(parent)
{
    // 数据库连接由 DbPool 按线程创建，这里不再建全局连接
}
