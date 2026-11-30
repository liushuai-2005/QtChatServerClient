# Qt 即时通讯与云端文件管理系统

基于 Qt 5.14.2 + C++ 的 C/S 架构项目，客户端与服务端通过自定义 PDU 协议通信，支持注册登录、好友管理、点对点聊天以及云端文件管理。

## 功能

- 用户注册 / 登录（密码加盐二次哈希）
- 好友关系管理与在线用户列表
- 点对点即时聊天
- 文件上传 / 下载 / 删除 / 重命名 / 目录切换
- MD5 秒传、断点续传、分片传输
- 服务端线程池、数据库连接池、PDU 内存池

## 目录结构

- `Client/`：客户端工程
- `Server/`：服务端工程

## 编译

### Windows

使用 Qt 5.14.2（MinGW 64-bit）打开 `Client/Client.pro` 和 `Server/Server.pro` 分别构建。

命令行编译时请使用 Qt 配套的 MinGW 7.3 工具链，避免与系统里更新版本的 GCC 混用：

```bash
qmake Client.pro -o Makefile.qt
mingw32-make -f Makefile.qt -j4
```

### Linux（Ubuntu）

代码为纯 Qt 实现，无平台专属 API，可直接在 Linux 下编译。

```bash
sudo apt install -y qtbase5-dev qtbase5-dev-tools libqt5sql5-mysql build-essential
bash build_linux.sh
```

## 运行前准备

1. 安装 MySQL，创建数据库 `mydb2509` 及 `user_info`、`friend` 表。可直接导入建库脚本：

```bash
mysql -uroot -p < db/schema.sql
```

2. 按本地环境修改 `Server/operatedb.cpp` 中的 MySQL 连接参数。
3. 旧库升级时需保证密码字段长度能存放 64 位哈希，并补 `salt` 列：

```sql
ALTER TABLE user_info
  MODIFY COLUMN pwd varchar(64) NOT NULL,
  ADD COLUMN salt varchar(64) NOT NULL DEFAULT '' AFTER pwd;
```

4. 先启动 `Server`，再启动 `Client`。服务端会在配置目录下自动创建 `filesys` 根目录。
