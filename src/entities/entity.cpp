#include "entity.h"
#include <QPainter>
#include "eventbus.h"

Entity::Entity(QGraphicsItem* parent) : QGraphicsPixmapItem(parent)
{
    setZValue(10);
    initDebugHurt();
    initDebugAttack();

    animator.setFrameChangedCallback([this](int newFrame, int oldFrame){
        onAnimationFrameChanged(newFrame, oldFrame);
    });
}

void Entity::onAnimationFrameChanged(int newFrame, int oldFrame)
{
    Q_UNUSED(oldFrame);

    if(m_activeSkill == nullptr || currentState != EntityState::Casting)
    {
        return;
    }
    m_activeSkill->onFrameEvent(newFrame);
}

void Entity::tick(qreal dt)
{
    if(hitCooldownTimer > 0.0) hitCooldownTimer -= dt;
    if(hurtStunTimer > 0.0) hurtStunTimer -= dt;
    if(knockbackTimer > 0.0) knockbackTimer -= dt;

    tickSkills(dt);
    stunManage(dt);
    updateState();
    updateAnimation();
}

void Entity::tickSkills(qreal dt)
{
    for(auto& entry : m_skills)
    {
        entry.second->update(dt);
    }
}

// Gravity design for jumping and landing
void Entity::applyGravity(qreal dt, bool jumpPressed, qreal jumpSpeed)
{
    if(currentState == EntityState::Attack && isOnGround)
    {
        return;
    }
    if(jumpPressed && (isOnGround || jumpCount < maxJumpCount))
    {
        speedY = 0.0;
        speedY = jumpSpeed;
        isOnGround = false;
        jumpCount ++;
        // qDebug()<<"jumpCount:"<<jumpCount<<"maxJumpCount:"<<maxJumpCount;
    }
    speedY += gravity * dt;
    setY(y()+ speedY * dt);

    if(y()> groundY)
    {
        setY(groundY);
        speedY = 0.0;
        isOnGround = true;
        jumpCount = 0;
    }
}

// Update character frame animation
void Entity::updateAnimation()
{
    switch(currentState)
    {
        case EntityState::Idle:   animator.play("idle"); break;
        case EntityState::Walk:   animator.play("walk"); break;
        case EntityState::Run:    animator.play("run"); break;
        case EntityState::Jump:   animator.play("jump"); break;
        case EntityState::Chase:  animator.play("chase"); break;
        case EntityState::Hurt:   animator.play("hurt"); break;
        case EntityState::Dead:   animator.play("dead"); break;
        case EntityState::Attack:
            if(m_isDashAttacking)
            {
                animator.play("attack_dash");
            }else{
                animator.play("attack" + QString::number(m_comboIndex));
            }
            break;
        case EntityState::Casting:
            if(m_activeSkill != nullptr)
            {
                animator.play(m_activeSkill->getConfig().animationName);
            }
            break;
        default: break;
    }
    setScale(scaleFactor);
    animator.update();
    QPixmap currentPix = animator.getCurrentPixmap();
    if(!currentPix.isNull())
    {
        setPixmap(currentPix);
    }

    updateDebugHurt();
    updateDebugAttack();
}

void Entity::clampRolePos()
{
    qreal halfWidth = 60;
    if(x() - halfWidth < minXBound)
    {
        setX(minXBound + halfWidth);
    }
    if(x() + halfWidth > maxXBound)
    {
        setX(maxXBound - halfWidth);
    }
}

Skill* Entity::getSkill (const QString& skillId) const
{
    auto found = m_skills.find(skillId);
    if(found == m_skills.end())
    {
        return nullptr;
    }
    return found->second.get();
}

void Entity::takeDamage(int attack, Entity* attacker,
                        qreal customKnockbackSpeed, qreal customKnockbackDuration)
{
    if(m_isDead)
    {
        return;
    }
    bool hasCustomKnockbackSpeed = (customKnockbackSpeed > 0.0 && attacker != nullptr);
    bool canApplyDamage = (hitCooldownTimer <= 0);

    if(!hasCustomKnockbackSpeed && !canApplyDamage) return;

    if(!isSuperArmor())
    {
        hurtStunTimer = HURT_STUN_TIME;
        calculateKnockback(attacker, customKnockbackSpeed, customKnockbackDuration);
    }

    if(canApplyDamage)
    {
        int finalDamage = calcFinalDamage(attack, stats.runtime.defense);
        stats.runtime.hp -= finalDamage;
        damageSfx();
        floatingDamageText(finalDamage);
        hitCooldownTimer = HIT_COOLDOWN_TIME;

        if(stats.runtime.hp <= 0)
        {
            stats.runtime.hp = 0;
            m_isDead = true;
            onDeath(finalDamage, attacker);
        }else{
            onHurt(finalDamage, attacker);
        }
    }
}

void Entity::damageSfx()
{
    soundEventData data;
    data.ownerName = "general";
    data.actionName = "damage";
    EventBus::getInstance().publish(EventType::PlaySfx, &data);
}

void Entity::floatingDamageText(int damage)
{
    DamageEventData dmgData;
    dmgData.damage = damage;
    dmgData.x = x();
    dmgData.y = y();
    dmgData.isPlayerHurt = (faction == Faction::Player);
    EventBus::getInstance().publish(EventType::ShowDamageText, &dmgData);
}

void Entity::calculateKnockback(Entity* attacker, qreal customKnockbackSpeed, qreal customKnockbackDuration)
{
    if(attacker)
    {
        killer = attacker;
        qreal forceDir =  attacker->transform().m11()>0 ? 1.0 : -1.0;
        if(customKnockbackSpeed > 0.0)
        {
            knockbackSpeed = customKnockbackSpeed * forceDir;
            knockbackTimer = customKnockbackDuration;
            return;
        }
        knockbackSpeed = 200.0 * forceDir;
        knockbackTimer = 0.2;
        if(attacker->m_isDashAttacking)
        {
            knockbackSpeed = 1000.0 * forceDir;
            knockbackTimer = 0.5;
        }
        if(attacker->m_comboIndex == 3)
        {
            knockbackSpeed = 1000.0 * forceDir;
            knockbackTimer = 0.3;
        }
    }
}

void Entity::stunManage(qreal dt)
{
    if(isStunned())
    {
        if(knockbackTimer > 0.0)
        {
            setX(x()+ knockbackSpeed * dt);
        }
        applyGravity(dt, false, 0);
    }else{
        update(dt);
    }
    clampRolePos();
}

QRectF Entity::getHurtBox() const
{
    qreal boxWidth = frameWidth * 0.4;
    qreal boxHeight = frameHeight * 0.8;

    qreal left = x() - (boxWidth/2.0);
    qreal top = y() - frameHeight * 0.9;

    return QRectF(left, top, boxWidth, boxHeight);
}

void Entity::initDebugHurt()
{
    debugHurtBox = new QGraphicsRectItem(this);
    debugHurtBox->setPen(QPen(Qt::yellow, 2));
    debugHurtBox->setBrush(Qt::NoBrush);
    debugHurtBox->setZValue(99);
    debugHurtBox->setVisible(false);
}

void Entity::initDebugAttack()
{
    debugAttackBox = new QGraphicsRectItem(this);
    debugAttackBox->setPen(QPen(Qt::red, 2));
    debugAttackBox->setBrush(Qt::NoBrush);
    debugAttackBox->setZValue(100);
    debugAttackBox->setVisible(false);
}

void Entity::updateDebugHurt()
{
    if(debugHurtBox)
    {
        QRectF worldRect = getHurtBox();
        QRectF localRect = worldRect.translated(-x(), -y());
        debugHurtBox->setRect(localRect);
        debugHurtBox->setVisible(m_debugBoxesVisible);
    }
}

void Entity::updateDebugAttack()
{
    if(debugAttackBox)
    {
        if(m_debugBoxesVisible && isAttackActive())
        {
            debugAttackBox->setVisible(true);
            QRectF worldRect = getAttackBox();
            QRectF localRect = worldRect.translated(-x(), -y());
            if(transform().m11()< 0)
            {
                localRect.setLeft(-localRect.left());
                localRect.setRight(-localRect.right());
            }
            debugAttackBox->setRect(localRect);
        }else{
            debugAttackBox->setVisible(false);
        }
    }
}

void Entity::setDebugBoxesVisible(bool visible)
{
    m_debugBoxesVisible = visible;
    if(debugHurtBox)
    {
        debugHurtBox->setVisible(visible);
    }
    if(debugAttackBox && !visible)
    {
        debugAttackBox->setVisible(false);
    }
}

bool Entity::isSuperArmor() const
{
    return currentState == EntityState::Casting
            && m_activeSkill != nullptr
           && !m_activeSkill->getConfig().isInterruptible;
}

void Entity::restoreMp(int amount)
{
    stats.runtime.mp += amount;
    if(stats.runtime.mp > stats.base.maxMp)
    {
        stats.runtime.mp = stats.base.maxMp;
    }
}

void Entity::spendMp(int amount)
{
    stats.runtime.mp -= amount;
    if(stats.runtime.mp < 0)
    {
        stats.runtime.mp = 0;
    }
}