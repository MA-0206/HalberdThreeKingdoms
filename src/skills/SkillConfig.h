#ifndef SKILLCONFIG_H
#define SKILLCONFIG_H

#include <QString>
#include <vector>

enum class SkillEventType {
    SpawnHitBox,
    SpawnEffect,
    SpawnProjectile,
    PlaySfx
};

struct SkillEvent {
    int frame = 0;
    SkillEventType eventType = SkillEventType::SpawnHitBox;

    qreal damageMultiplier = 1.0;
    qreal hitBoxOffsetX = 0.0;
    qreal hitBoxOffsetY = 0.0;
    qreal hitBoxWidth = 0.0;
    qreal hitBoxHeight = 0.0;
    qreal hitBoxDuration = 0.0;
    qreal knockbackSpeed = 0.0;
    qreal knockbackDuration = 0.0;
    bool hitBoxFollow = false;

    QString effectId;
    bool effectAttach = false;
    qreal effectOffsetX = 0.0;
    qreal effectOffsetY = 0.0;

    QString projectileId;
    qreal projectileOffsetX = 0.0;
    qreal projectileOffsetY = 0.0;

    QString sfxName;
};

struct SkillConfig {
    QString id;
    QString name;
    QString description;
    QString animationName;
    int mpCost = 0;
    int mpCostGrowthPerLevel = 0;
    qreal coolDown = 0.0;
    bool isInterruptible = true;
    bool isAirborne = false;
    qreal dashDistance = 0.0;
    int learnMeritCost = 0;
    qreal damageGrowthPerLevel = 0.0;
    std::vector<SkillEvent> events;
};

struct EffectConfig {
    QString id;
    QString animName;
    int totalFrames = 1;
    int rows = 1;
    int cols = 1;
    int tickRate = 1;
    bool loop = false;
    QString anchor = QStringLiteral("center");
    int zValue = 50;
    qreal scale = 1.0;
};

#endif // SKILLCONFIG_H
