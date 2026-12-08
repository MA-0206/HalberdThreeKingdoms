#include "eventbus.h"

EventBus::Token EventBus::subscribe(const std::string& eventName, Callback callback)
{
    Token token = m_nextToken++;
    m_listeners[eventName].push_back({token, std::move(callback)});
    return token;
}

void EventBus::unsubscribe(const std::string& eventName, Token token)
{
    auto it = m_listeners.find(eventName);
    if(it == m_listeners.end()) return;

    auto& vec = it->second;
    vec.erase(std::remove_if(vec.begin(), vec.end(),[token](const Listener& listener){
                   return listener.token == token;}),vec.end());
}

void EventBus::publish(const std::string& eventName, void* data)
{
    auto it = m_listeners.find(eventName);
    if(it == m_listeners.end()) return;
    auto listenerCopy = it->second;
        for(auto& listener : listenerCopy)
        {
            listener.callback(data);
        }
}
