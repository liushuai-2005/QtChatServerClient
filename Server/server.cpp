#include "mytcpserver.h"
#include "server.h"
#include "filehash.h"
#include "ui_server.h"

#include <QFile>
#include <QDebug>
#include <QDir>
#include <QRegularExpression>

Server::Server(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Server)
{
    ui->setupUi(this);
    loadConfig();
    // 确保文件根目录存在，否则注册时 mkdir 用户目录会失败（父目录不存在）
    QDir().mkpath(m_strRootPath);
    FileHash::instance().load(m_strRootPath); // 加载秒传哈希索引
    MyTcpServer::getInstance().listen(QHostAddress(m_strIP),m_usPort);
}

Server::~Server()
{
    delete ui;
}

void Server::loadConfig()
{
    QFile file(":/server.config");
    if(file.open(QIODevice::ReadOnly)){
        QString strData = QString (file.readAll());
        qDebug() << "strData" << strData;
        // 兼容 CRLF 与 LF：Windows 下文件是 \r\n，Linux/仓库检出后可能是 \n
        QStringList strList = strData.split(QRegularExpression("[\r\n]+"), QString::SkipEmptyParts);
        if(strList.size() < 3){
            qDebug() << "配置文件格式错误，期望 3 行，实际" << strList.size();
            file.close();
            return;
        }
        m_strIP = strList[0];
        m_usPort = strList[1].toUShort();
        m_strRootPath = strList[2];
        qDebug()<<"strIP"<<m_strIP<<"usPort"<<m_usPort << "m_strRootPath" << m_strRootPath;
        file.close();//释放
    }else{
        qDebug()<<"打开文件失败";
    }
}

Server &Server::getInstance()
{
    static Server instance;
    return instance;

}
