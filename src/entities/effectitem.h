#ifndef EFFECTITEM_H
#define EFFECTITEM_H

#include <QGraphicsPixmapItem>
#include "SkillConfig.h"
#include "animator.h"

class Entity;

struct EffectSpawnRequest {
    QString effectId;
    bool attach = false;
    Entity* attachEntity = nullptr;
    qreal x = 0.0;
    qreal y = 0.0;
};

class EffectItem : public QGraphicsPixmapItem
{
public:
    EffectItem(const EffectConfig& config);

    void tick();
    bool isFinished() const;
private:
    void initFromConfig();

    EffectConfig m_config;
    Animator m_animator;

    const QString EFFECT_PATH = ":/assets/images/effects/";

};

#endif // EFFECTITEM_H
