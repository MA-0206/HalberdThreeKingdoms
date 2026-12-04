#include "eventbus.h"

void EventBus::subscribe(const std::string& eventName, Callback callback)
{
    m_listeners[eventName].push_back(callback);
}

void EventBus::publish(const std::string& eventName, void* data)
{
    if(m_listeners.find(eventName) != m_listeners.end())
    {
        for(auto& callback : m_listeners[eventName])
        {
            callback(data);
        }
    }
}
