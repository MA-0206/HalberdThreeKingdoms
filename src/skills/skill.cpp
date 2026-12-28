#include "skill.h"
#include "entity.h"
#include "eventbus.h"
#include "world.h"
#include "jsonparser.h"
#include <cmath>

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
        // qDebug()<<"skill"<<m_config.id<<"spawn hitbox at frame" <<event.frame;
        excuteHitBox(event);
        break;
    case SkillEventType::SpawnEffect:
        // qDebug()<<"skill" << m_config.id << "spawnEffect" <<event.effectId
        //          << "at frame" << event.frame;
        excuteSpawnEffect(event);
        break;
    case SkillEventType::SpawnProjectile:
        excuteSpawnProjectile(event);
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

void Skill::excuteHitBox(const SkillEvent& event)
{
    if(m_caster == nullptr || m_caster->getWorld() == nullptr) return;

    qreal facingFactor = (m_caster->transform().m11() > 0) ? 1.0 : -1.0;

    qreal centerX = m_caster->x() + event.hitBoxOffsetX * facingFactor;
    qreal centerY = m_caster->y() + event.hitBoxOffsetY;

    QRectF hitboxRect(centerX - event.hitBoxWidth/2, centerY - event.hitBoxHeight/2,
                      event.hitBoxWidth, event.hitBoxHeight);
    int attackValue = static_cast<int>(std::round
                        (m_caster->getStats().runtime.attack * event.damageMultiplier));
    m_caster->getWorld()->spawnHitBox(hitboxRect, attackValue, m_caster->faction,m_caster,
                                      event.hitBoxDuration, event.knockbackSpeed,event.knockbackDuration);
}

void Skill::excuteSpawnEffect(const SkillEvent& event)
{
    if(m_caster == nullptr || m_caster->getWorld() == nullptr) return;

    EffectSpawnRequest request;
    request.effectId = event.effectId;
    request.attach = event.effectAttach;

    if(event.effectAttach)
    {
        request.attachEntity = m_caster;
        request.x = event.effectOffsetX;
        request.y = event.effectOffsetY;
    }else{
        qreal facingFactor = (m_caster->transform().m11()) > 0 ? 1.0 : -1.0;
        request.x =  m_caster->x() + event.effectOffsetX * facingFactor;
        request.y = m_caster->y() + event.effectOffsetY;
    }

    m_caster->getWorld()->requestSpawnEffect(request);
}

void Skill::excuteSpawnProjectile(const SkillEvent& event)
{
    if(m_caster == nullptr || m_caster->getWorld() == nullptr) return;

    ProjectileConfig config = JsonParser::getInstance().getProjectileConfig(event.projectileId);
    if(config.id.isEmpty())
    {
        qDebug()<<"Skill::excuteSpawnProjectile: the projectileConfig get failed:"<< event.projectileId;
        return;
    }

    qreal director = (m_caster->transform().m11() > 0) ? 1.0 : -1.0;
    qreal startX = m_caster->x() + event.projectileOffsetX * director;
    qreal startY = m_caster->y() + event.projectileOffsetY;
    int direction = (director > 0) ? 1 : -1;

    m_caster->getWorld()->spawnProjectileItems(config, m_caster, startX, startY, direction);
}