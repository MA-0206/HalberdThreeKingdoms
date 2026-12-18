#include "skill.h"
#include "entity.h"
#include "eventbus.h"

Skill::Skill(const SkillConfig& config, Entity* caster)
    :m_config(config), m_caster(caster)
{

}

bool Skill::tryCast()
{
    if(m_caster == nullptr) return false;
    if(m_currentCoolDown > 0.0) return false;
    if(m_caster->getStats().runtime.mp < m_config.mpCost) return false;

    m_caster->spendMp(m_config.mpCost);
    m_currentCoolDown = m_config.coolDown;
    return true;
}

void Skill::update(qreal dt)
{
    if(m_currentCoolDown > 0.0)
    {
        m_currentCoolDown -= dt;

        if(m_currentCoolDown < 0.0)
        {
            m_currentCoolDown = 0.0;
        }
    }
}

qreal Skill::getCoolDownRatio() const
{
    if(m_config.coolDown <= 0.0)
    {
        return 0.0;
    }
    return m_currentCoolDown/m_config.coolDown;
}

void Skill::onFrameEvent(int frame)
{
    for(const SkillEvent& event : m_config.events)
    {
        if(event.frame == frame)
        {
            excuteEvent(event);
        }
    }
}

void Skill::excuteEvent(const SkillEvent& event)
{
    switch(event.eventType)
    {
    case SkillEventType::SpawnHitBox:
        qDebug()<<"skill"<<m_config.id<<"spawn hitbox at frame" <<event.frame;
        break;
    case SkillEventType::SpawnEffect:
        qDebug()<<"skill" << m_config.id << "spawnEffect" <<event.effectId
                 << "at frame" << event.frame;
        break;
    case SkillEventType::PlaySfx:
        excutePlaySfx(event);
        break;
    };
}

void Skill::excutePlaySfx(const SkillEvent& event)
{
    soundEventData data;
    data.ownerName = m_caster->getName();
    data.actionName = event.sfxName;
    EventBus::getInstance().publish(EventType::PlaySfx, &data);
}