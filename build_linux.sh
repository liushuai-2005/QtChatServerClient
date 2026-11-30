#!/usr/bin/env bash
# NetDisk 在 Ubuntu 上的编译脚本
# 用法：在项目根目录执行  bash build_linux.sh

set -e

echo "==> 1/3 检查 Qt5 与 MySQL 驱动"
dpkg -s qtbase5-dev >/dev/null 2>&1 || {
  echo "缺少 qtbase5-dev，请先执行："
  echo "  sudo apt update"
  echo "  sudo apt install -y qtbase5-dev qtbase5-dev-tools libqt5sql5-mysql build-essential"
  exit 1
}
dpkg -s libqt5sql5-mysql >/dev/null 2>&1 || {
  echo "缺少 libqt5sql5-mysql（Qt 的 MySQL 驱动插件），请先执行："
  echo "  sudo apt install -y libqt5sql5-mysql"
  exit 1
}
echo "    依赖齐全"

echo "==> 2/3 编译服务端"
cd Server
qmake Server.pro -o Makefile.linux
make -f Makefile.linux -j"$(nproc)"
cd ..

echo "==> 3/3 编译客户端"
cd Client
qmake Client.pro -o Makefile.linux
make -f Makefile.linux -j"$(nproc)"
cd ..

echo ""
echo "编译完成：Server/Server  Client/Client"
echo ""
echo "运行前确认："
echo "  1. MySQL 已启动，且已导入 db/schema.sql"
echo "  2. operatedb.cpp 里的账号密码与本机 MySQL 一致"
echo "  3. 服务端在 Server 目录下启动（filesys 用的是相对路径 ./filesys）"
