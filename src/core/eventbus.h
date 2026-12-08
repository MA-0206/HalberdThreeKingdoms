#ifndef EVENTBUS_H
#define EVENTBUS_H

#include <QObject>
#include <functional>
#include <string>
#include <map>
#include <vector>

namespace EventType {
    const std::string PlaySfx = "PlaySfx";
    const std::string PlayBgm = "PlayBgm";
    const std::string PlayHitSound = "PlayHitSound";
    const std::string ShowDamageText = "ShowDamageText";
}

struct soundEventData {
    QString ownerName;
    QString actionName;
};

struct DamageEventData {
    int damage;
    qreal x;
    qreal y;
    bool isPlayerHurt;
};

class EventBus
{
public:
    static EventBus& getInstance(){
        static EventBus instance;
        return instance;
    }

    using Callback = std::function<void(void* data)>;
    using Token = quint64;

    Token subscribe(const std::string& eventName, Callback callback);
    void unsubscribe(const std::string& eventName, Token token);
    void publish(const std::string& eventName, void* data = nullptr);

private:
    struct Listener {
        Token token;
        Callback callback;
    };

    EventBus() = default;

    std::map<std::string, std::vector<Listener>> m_listeners;
    Token m_nextToken = 1;
};

#endif // EVENTBUS_H
