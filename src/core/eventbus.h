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
}

struct soundEventData{
    QString ownerName;
    QString actionName;
};

class EventBus
{
public:
    static EventBus& getInstance(){
        static EventBus instance;
        return instance;
    }

    using Callback = std::function<void(void* data)>;

    void subscribe(const std::string& eventName, Callback callback);
    void publish(const std::string& eventName, void* data = nullptr);


private:
    EventBus() = default;
    std::map<std::string, std::vector<Callback>> m_listeners;
};

#endif // EVENTBUS_H
