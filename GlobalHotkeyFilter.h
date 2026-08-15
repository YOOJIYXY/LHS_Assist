#pragma once

#include <QObject>
#include <QAbstractNativeEventFilter>

#define HOTKEY_ID 10086

class GlobalHotkeyFilter : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    static GlobalHotkeyFilter* instance(); // 单例访问方法

    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;
    bool setHotKey(const QString& shortcut); // 设置/更新热键

signals:
    void emergencyHotkeyPressed(); // 热键触发信号

private:
    explicit GlobalHotkeyFilter(QObject* parent = nullptr);
    ~GlobalHotkeyFilter();

    void unregisterHotKey();

    static GlobalHotkeyFilter* m_instance;
    int m_modifiers;
    int m_key;
    bool m_registered;
};