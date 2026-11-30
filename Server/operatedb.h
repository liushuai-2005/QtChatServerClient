#ifndef OPERATEDB_H
#define OPERATEDB_H

#include <QObject>
#include <QSqlDatabase>

class OperateDB : public QObject
{
    Q_OBJECT
public:
    //单例
    static OperateDB& getInstance();

    void connect();
    ~OperateDB();
    bool handleRegist(char* caName,const char* caPwd);
    bool handleLogin(char* caName,const char* caPwd);
    void handleOffline(const char* caName);
    int handleFindUser(const char* caName);
    QStringList handleOnlineUser();
    int handleAdjudgeAddFriend(const char* caCurName,const char* caTarName);
    bool handleAgreeAddFriend(const char* caCurName,const char* caTarName);
    QStringList handleUpdateFriend(const char* caName);
    bool handleDeleteFriend(const char* caCurName,const char* caTarName);
    
    
private:
    explicit OperateDB(QObject *parent = nullptr);
    OperateDB(const OperateDB& instance) = delete;
    OperateDB& operator=(const OperateDB&) = delete;
    // 连接交由 DbPool 按线程管理，此处不再持有单一 QSqlDatabase

signals:

};

#endif // OPERATEDB_H
