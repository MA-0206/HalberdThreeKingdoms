#ifndef HITBOX_H
#define HITBOX_H

#include <QRectF>
#include "EntityData.h"

class Entity;

struct HitBox {
    QRectF box;
    int attack = 0;

    Faction faction = Faction::Neutral;
    Entity* attacker = nullptr;
    qreal remainingTime = 0.0;
    qreal knockbackSpeed = 0.0;
    qreal knockbackDuration = 0.0;

    bool followAttacker = false;
    qreal followNearEdgeOffset = 0.0;
    qreal followFarEdgeOffset = 0.0;
    qreal followCenterYOffset = 0.0;
    qreal followHeight = 0.0;
};

#endif // HITBOX_H
