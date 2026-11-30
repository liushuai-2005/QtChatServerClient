#ifndef CAPTCHA_H
#define CAPTCHA_H

#include <QString>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>

// 登录验证码工具（课堂用文本验证码版本）。
// 服务端生成验证码并缓存，登录时校验；生产环境应改用图形验证码并加超时/失败次数限制。
class Captcha
{
public:
    static Captcha &instance()
    {
        static Captcha obj;
        return obj;
    }

    // 为用户生成一个 6 位验证码并缓存，返回验证码文本
    QString generate(const QString &user)
    {
        QString code;
        const char *chars = "0123456789ABCDEFGHJKLMNPQRSTUVWXYZ";
        for (int i = 0; i < 6; ++i) {
            code += QChar(chars[qrand() % 35]);
        }
        QMutexLocker locker(&m_mutex);
        m_codes.insert(user, code);
        return code;
    }

    // 校验（成功后立即失效，防止重放）
    bool verify(const QString &user, const QString &code)
    {
        QMutexLocker locker(&m_mutex);
        QString expect = m_codes.value(user);
        if (!expect.isEmpty() && expect.compare(code, Qt::CaseInsensitive) == 0) {
            m_codes.remove(user);
            return true;
        }
        return false;
    }

private:
    Captcha() {}
    Captcha(const Captcha&) = delete;
    Captcha& operator=(const Captcha&) = delete;

    QMutex m_mutex;
    QHash<QString, QString> m_codes; // user -> code
};

#endif // CAPTCHA_H
