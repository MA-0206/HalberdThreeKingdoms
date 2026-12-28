#ifndef PROJECTILECONFIG_H
#define PROJECTILECONFIG_H

#include <QString>

struct ProjectileConfig {
    QString id;
    QString animName;
    int totalFrames = 0;
    int rows = 0;
    int cols = 0;
    int tickRate = 0;
    bool loop = false;
    QString anchor = QStringLiteral("center");
    int zValue = 50;
    qreal scale = 1.0;

    qreal speed = 0.0;
    int startMoveFrame = 0;
    int explodeFrame = -1;

    qreal hitBoxWidth = 0.0;
    qreal hitBoxHeight = 0.0;
    qreal hitBoxOffsetX = 0.0;
    qreal hitBoxOffsetY = 0.0;
    qreal damageMultiplier = 0.0;

    qreal knockbackSpeed = 0.0;
    qreal knockbackDuration = 0.0;

    qreal explosionHitBoxWidth = 0.0;
    qreal explosionHitBoxHeight = 0.0;
    qreal explosionDamageMultiplier = 0.0;
};

#endif // PROJECTILECONFIG_H
