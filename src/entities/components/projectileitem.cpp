#include "projectileitem.h"
#include "entity.h"
#include "world.h"

ProjectileItem::ProjectileItem(const ProjectileConfig& config, Entity* owner, World* world,
                               qreal startX, qreal startY, int direction, qreal damageScale)
    :m_projectile(config), m_owner(owner), m_world(world), m_direction(direction), m_damageScale(damageScale)
{
    initFromConfig();
    setX(startX);
    setY(startY);
}

void ProjectileItem::initFromConfig()
{
    QString sheetPath = ":/assets/images/effects/" + m_projectile.animName;
    m_animator.addAnimation(m_projectile.animName, sheetPath, m_projectile.totalFrames,
                            m_projectile.rows, m_projectile.cols, m_projectile.tickRate);
    m_animator.play(m_projectile.animName);

    int frameWidth = m_animator.getFrameWidth();
    int frameHeight = m_animator.getFrameHeight();

    if(m_projectile.anchor == QStringLiteral("foot"))
    {
        setOffset(-frameWidth/2.0, -frameHeight);
    }else {
        setOffset(-frameWidth/2.0, -frameHeight/2.0);
    }

    setZValue(m_projectile.zValue);
    setScale(m_projectile.scale);

    if(m_direction < 0)
    {
        setTransform(QTransform::fromScale(-1, 1));
    }

    QPixmap pix = m_animator.getCurrentPixmap();
    if(!pix.isNull())
    {
        setPixmap(pix);
    }
    qDebug()<<"the projectile init successed:" << sheetPath;

    qDebug() << "initFromConfig: frameWidth=" << frameWidth
             << "frameHeight=" << frameHeight
             << "offsetX=" << offset().x()
             << "offsetY=" << offset().y()
             << "scale=" << scale();
}

void ProjectileItem::tick(qreal dt)
{
    if(m_isFinished) return;

    m_animator.update();
    QPixmap pix = m_animator.getCurrentPixmap();
    if(!pix.isNull())
    {
        setPixmap(pix);
    }

    int currentFrame = m_animator.getCurrentFrame();

    if(currentFrame > m_projectile.startMoveFrame && currentFrame < m_projectile.explodeFrame)
    {
        setX(x() + m_projectile.speed * dt * m_direction);
        checkCollision();
    }

    if(currentFrame >= m_projectile.explodeFrame && !m_hasExploded)
    {
        explode();
        m_hasExploded = true;
    }

    if(m_animator.isFinshed())
    {
        m_isFinished = true;
    }
}

void ProjectileItem::checkCollision()
{
    if(m_owner == nullptr || m_world == nullptr) return;

    QRectF damageBox(x() - m_projectile.hitBoxWidth/2,
                        y() + m_projectile.hitBoxOffsetY - m_projectile.hitBoxHeight/2,
                        m_projectile.hitBoxWidth, m_projectile.hitBoxHeight);

    int finalDamage = static_cast<int>(std::round
                    (m_owner->getStats().runtime.attack * m_projectile.damageMultiplier * m_damageScale));

    for(Entity* enemy : m_world->getEnemies())
    {
        if(enemy->isDead()) continue;
        if(damageBox.intersects(enemy->getHurtBox()))
        {
            enemy->takeDamage(finalDamage, m_owner,
                            m_projectile.knockbackSpeed, m_projectile.knockbackDuration);
        }
    }
}

void ProjectileItem::explode()
{
    if(m_owner == nullptr || m_world == nullptr) return;

    if(m_projectile.explosionHitBoxWidth > 0.0 && m_projectile.explosionHitBoxHeight > 0.0)
    {
        QRectF explodeBox(x() - m_projectile.explosionHitBoxWidth/2,
                          y() + m_projectile.hitBoxOffsetY - m_projectile.explosionHitBoxHeight/2,
                          m_projectile.explosionHitBoxWidth, m_projectile.explosionHitBoxHeight);

    int finalExplodeDamage = static_cast<int>(std::round
                (m_owner->getStats().runtime.attack * m_projectile.explosionDamageMultiplier * m_damageScale));

    m_world->spawnHitBox(explodeBox, finalExplodeDamage, m_owner->faction, m_owner, 0.15,
                         m_projectile.knockbackSpeed, m_projectile.knockbackDuration);
    }
}
