#ifndef PROJECTILEITEM_H
#define PROJECTILEITEM_H

#include <QGraphicsPixmapItem>
#include "ProjectileConfig.h"
#include "animator.h"

class Entity;
class World;

class ProjectileItem : public QGraphicsPixmapItem
{
public:
    ProjectileItem(const ProjectileConfig& config, Entity* owner, World* world,
                    qreal startX, qreal startY, int direction, qreal damageScale = 1.0);

    void tick(qreal dt);
    bool isFinished() const {return m_isFinished;}

private:
    void initFromConfig();
    void checkCollision();
    void explode();

    ProjectileConfig m_projectile;
    Animator m_animator;
    Entity* m_owner = nullptr;
    World* m_world = nullptr;
    int m_direction = 1;
    bool m_hasExploded = false;
    bool m_isFinished = false;
    qreal m_damageScale = 1.0;
};

#endif // PROJECTILEITEM_H
