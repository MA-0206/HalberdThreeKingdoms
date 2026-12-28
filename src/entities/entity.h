#ifndef ENTITY_H
#define ENTITY_H

#include <QGraphicsPixmapItem>
#include "Animator.h"
#include "EntityData.h"
#include "skill.h"


class World;

class Entity : public QGraphicsPixmapItem
{
public:
    Entity(QGraphicsItem* parents = nullptr);
    virtual ~Entity() = default;

    qreal minXBound = 0.0;
    qreal maxXBound = 99999.0;

    Entity* killer = nullptr;
    Faction faction = Faction::Neutral;

    virtual void update(qreal dt)= 0;

    const EntityStats& getStats()const {return stats;}
    QString getName() const {return stats.runtime.name;}
    bool isDead() const {return m_isDead;}
    bool isStunned() const {return hurtStunTimer > 0.0;}
    bool canBeRemoved() const {return m_isDead && animator.isFinshed();}
    void setGroundY(qreal value) {groundY = value;}
    virtual bool isAttackActive() const {return false;}
    virtual QRectF getAttackBox() const {return QRectF();}
    virtual QRectF getHurtBox() const;

    void tick(qreal dt);
    void tickSkills(qreal dt);
    void takeDamage(int attack, Entity* attacker = nullptr,
                    qreal customKnockbackSpeed = 0.0,
                    qreal customKnockbackDuration = 0.0);
    void restoreMp(int amount);
    void spendMp(int amount);
    Skill* getSkill(const QString& skillId) const;
    World* getWorld() const {return m_world;}
    void setWorld(World* world){m_world = world;}
    void setDebugBoxesVisible(bool visible);
protected:
    virtual void updateState() = 0;
    virtual void onHurt(int damage, Entity* attacker){}
    virtual void onDeath(int damage, Entity* attacker){}

    void onAnimationFrameChanged(int newFrame, int oldFrame);
    void applyGravity(qreal dt, bool JumpPressed, qreal jumpSpeed);
    void updateAnimation();
    void stunManage(qreal dt);
    void initDebugHurt();
    void initDebugAttack();
    void clampRolePos();
    void updateDebugHurt();
    void updateDebugAttack();
    void calculateKnockback(Entity* attacker = nullptr,
                            qreal customKnockbackSpeed = 0.0,
                            qreal customKnockbackDuration = 0.0);
    void floatingDamageText(int damage);
    void damageSfx();
    bool isSuperArmor() const;

    World* m_world = nullptr;
    EntityStats stats;
    Animator animator;
    EntityState currentState = EntityState::Idle;
    int frameWidth = 0;
    int frameHeight = 0;
    int jumpCount = 0;
    int maxJumpCount = 1;
    int maxComboCount = 1;
    int m_comboIndex = 1;
    qreal speedY = 0.0;
    qreal gravity = 2000.0;
    qreal groundY = 650.0;
    qreal hitCooldownTimer = 0.0;
    const qreal HIT_COOLDOWN_TIME = 0.2;
    qreal hurtStunTimer = 0.0;
    const qreal HURT_STUN_TIME = 0.2;
    qreal knockbackTimer = 0.0;
    qreal knockbackSpeed = 0.0;
    qreal scaleFactor = 1.0;
    bool isOnGround = false;
    bool m_isDead = false;
    bool m_isDashAttacking = false;
    bool m_debugBoxesVisible = false;

    std::map<QString, std::unique_ptr<Skill>> m_skills;
    Skill* m_activeSkill = nullptr;
    QGraphicsRectItem* debugHurtBox = nullptr;
    QGraphicsRectItem* debugAttackBox = nullptr;
};

#endif // ENTITY_H
