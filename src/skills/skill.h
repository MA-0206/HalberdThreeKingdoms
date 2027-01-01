#ifndef SKILL_H
#define SKILL_H

#include <QString>
#include "SkillConfig.h"

class Entity;

class Skill
{
public:
    Skill(const SkillConfig& config, Entity* caster);

    bool tryCast();
    void update(qreal dt);
    qreal getCoolDownRatio() const;
    const SkillConfig& getConfig() const {return m_config;}

    void onFrameEvent(int frame);

    int getSkillCurrentMpCost() const;
    qreal getDamageScale() const;
private:

    void excuteEvent(const SkillEvent& event);
    void excutePlaySfx(const SkillEvent& event);
    void excuteHitBox(const SkillEvent& event);
    void excuteSpawnEffect(const SkillEvent& event);
    void excuteSpawnProjectile(const SkillEvent& event);

    SkillConfig m_config;
    Entity* m_caster = nullptr;
    qreal m_currentCoolDown = 0.0;
};

#endif // SKILL_H
