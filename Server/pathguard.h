#ifndef PATHGUARD_H
#define PATHGUARD_H

#include <QString>
#include <QDir>
#include <QFileInfo>

// 服务端路径守卫：把客户端传来的路径约束在"用户根目录"内，阻止 ../ 越权。
// 客户端传来的路径形如 "./filesys/ls/dir"（自带 root 前缀，相对服务端工作目录）。
class PathGuard
{
public:
    // path 是否等于 root 或位于 root 之下
    static bool underRoot(const QString &path, const QString &root)
    {
        if (path == root) return true;
        return path.startsWith(root.endsWith('/') ? root : root + "/");
    }

    // 返回规范化后的绝对路径；非法（越界）返回空字符串
    static QString resolveWithin(const QString &rootPath, const QString &user, const QString &input)
    {
        if (rootPath.isEmpty() || user.isEmpty() || input.isEmpty()) {
            return QString();
        }

        // 用户根目录绝对路径，例如 <cwd>/filesys/ls
        const QString userRootAbs = QDir::cleanPath(QDir(rootPath + "/" + user).absolutePath());
        QString userRootCanonical = QDir(userRootAbs).canonicalPath();
        if (userRootCanonical.isEmpty()) userRootCanonical = userRootAbs;

        // 客户端传来的多为相对工作目录的路径：./filesys/ls/dir
        QString candidate = QDir::isAbsolutePath(input)
                ? QDir::cleanPath(input)
                : QDir::cleanPath(QDir::currentPath() + "/" + input);

        // 兜底：若按工作目录解析不在用户根内，再尝试直接按用户根目录解析纯相对路径
        if (!underRoot(candidate, userRootAbs)) {
            QString alt = QDir::cleanPath(userRootAbs + "/" + input);
            if (underRoot(alt, userRootAbs)) {
                candidate = alt;
            }
        }

        // 符号链接防护：对已存在的父目录做 canonicalPath 后再判边界。
        // 对上传新建的文件，父目录一定存在，故仍能拦住"经符号链接跳出"的攻击。
        QFileInfo fi(candidate);
        const QString parent = fi.absolutePath();
        QString parentCanonical = QDir(parent).canonicalPath();
        if (parentCanonical.isEmpty()) parentCanonical = parent;
        const QString effective = QDir::cleanPath(parentCanonical + "/" + fi.fileName());

        if (!underRoot(candidate, userRootAbs) || !underRoot(effective, userRootCanonical)) {
            return QString(); // 越权，拒绝
        }
        return candidate;
    }

    // 文件名是否安全（不含路径分隔符、不是 . 或 ..）
    static bool isSafeName(const QString &name)
    {
        if (name.isEmpty() || name == "." || name == "..") {
            return false;
        }
        return !name.contains('/') && !name.contains('\\') && !name.contains('\0');
    }
};

#endif // PATHGUARD_H
