#include "GlobalHotkeyFilter.h"
#include <QDebug>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

GlobalHotkeyFilter* GlobalHotkeyFilter::m_instance = nullptr;

GlobalHotkeyFilter* GlobalHotkeyFilter::instance()
{
    if (!m_instance)
        m_instance = new GlobalHotkeyFilter();
    return m_instance;
}

GlobalHotkeyFilter::GlobalHotkeyFilter(QObject* parent)
    : QObject(parent), m_modifiers(0), m_key(0), m_registered(false)
{
}

GlobalHotkeyFilter::~GlobalHotkeyFilter()
{
    unregisterHotKey();
}

bool GlobalHotkeyFilter::nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result)
{
    Q_UNUSED(result)
#ifdef Q_OS_WIN
        if (eventType == "windows_generic_MSG" || eventType == "windows_dispatcher_MSG")
        {
            MSG* msg = static_cast<MSG*>(message);
            if (msg->message == WM_HOTKEY && msg->wParam == HOTKEY_ID)
            {
                qDebug() << "全局热键被触发！";
                emit emergencyHotkeyPressed();
                return true;
            }
        }
#endif
    return false;
}

bool GlobalHotkeyFilter::setHotKey(const QString& shortcut)
{
    unregisterHotKey();
    qDebug() << "调用于:" << shortcut;

    if (shortcut.isEmpty())
        return false;

    QStringList parts = shortcut.split('+');
    if (parts.isEmpty())
        return false;

    int modifiers = 0;
    int key = 0;

    QString keyStr = parts.last().toLower();
    for (int i = 0; i < parts.size() - 1; ++i)
    {
        QString mod = parts[i].toLower();
        if (mod == "ctrl")
            modifiers |= MOD_CONTROL;
        else if (mod == "alt")
            modifiers |= MOD_ALT;
        else if (mod == "shift")
            modifiers |= MOD_SHIFT;
        else if (mod == "win")
            modifiers |= MOD_WIN;
    }

    if (keyStr.length() == 1 && keyStr[0].isLetter())
    {
        key = keyStr[0].toUpper().unicode();
    }
    else if (keyStr.startsWith('f'))
    {
        int fNum = keyStr.mid(1).toInt();
        if (fNum >= 1 && fNum <= 12)
            key = VK_F1 + (fNum - 1);
    }

    if (key == 0)
    {
        qDebug() << "快捷键解析失败：" << shortcut;
        return false;
    }

#ifdef Q_OS_WIN
    if (RegisterHotKey(nullptr, HOTKEY_ID, modifiers, key))
    {
        m_modifiers = modifiers;
        m_key = key;
        m_registered = true;
        qDebug() << "全局热键注册成功：" << shortcut;
        return true;
    }
    else
    {
        qDebug() << "全局热键注册失败，错误码：" << GetLastError();
        return false;
    }
#else
    return false;
#endif
}

void GlobalHotkeyFilter::unregisterHotKey()
{
#ifdef Q_OS_WIN
    if (m_registered)
    {
        UnregisterHotKey(nullptr, HOTKEY_ID);
        m_registered = false;
    }
#endif
}