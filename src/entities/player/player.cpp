#include "player.h"
#include "eventbus.h"
#include "soundmanager.h"
#include "jsonparser.h"

Player::Player(CharacterConfig& config, QGraphicsItem* parent):Entity(parent),myConfig(config)
{
    faction = Faction::Player;
    initStats();
    loadPlayerAssets();
    initSkills();
    setZValue(11);
}

// Initialize character status
void Player::initStats()
{
    maxJumpCount = 2;
    maxComboCount = 3;
    m_airSpeed = myConfig.walkSpeed;

    stats.base.name   = myConfig.name;
    stats.base.maxHp  = myConfig.baseHp;
    stats.base.maxMp  = myConfig.baseMp;
    stats.base.maxExp = myConfig.baseExp;
    stats.base.attack = myConfig.baseAttack;
    stats.base.defense = myConfig.baseDefense;

    stats.runtime.name = stats.base.name;
    stats.runtime.hp   = stats.base.maxHp;
    stats.runtime.mp   = stats.base.maxMp;
    stats.runtime.attack = stats.base.attack;
    stats.runtime.defense = stats.base.defense;
}

// Load the sprite sheet and calculate the size
void Player::loadPlayerAssets()
{
    QString path = ":/assets/images/characters/" + myConfig.name + "/";
    for(const auto& pair:myConfig.animations)
    {
        QString animName = pair.first;
        const AnimationConfig& cfg = pair.second;
        animator.addAnimation(animName ,QPixmap(path + animName), cfg.totalFrames,
                              cfg.rows, cfg.cols, cfg.tickRate);
    }

    animator.play("idle");
    frameWidth = animator.getFrameWidth();
    frameHeight = animator.getFrameHeight();
    setOffset(-frameWidth/2.0, -frameHeight);
    setPos(50,450);
    SoundManager::getInstance().loadCharacterSfx(myConfig.name);
}

void Player::initSkills()
{
    for(const QString& skillId : myConfig.SkillSlots)
    {
        if(skillId.isEmpty())
        {
            continue;
        }

        SkillConfig skillconfig = JsonParser::getInstance().getSkillConfig(skillId);
        if(skillconfig.id.isEmpty())
        {
            qDebug()<<"the skill id is Empty:"<< skillId;
            continue;
        }
        m_skills[skillId] = std::make_unique<Skill>(skillconfig, this);
        qDebug()<<"the skill is successed inited:"<< skillId;
    }
}

void Player::update(qreal dt)
{
    if(currentState == EntityState::Dead)
    {
        applyGravity(dt, false, 0);
        // m_gameTime = 0;
        return;
    }
    m_gameTime += dt;
    resetAttack(dt);
    updateInputDebounce();
    handleMove(dt);
    applyGravity(dt,jumpTrigger,myConfig.jumpSpeed);

}

void Player::resetAttack(qreal dt)
{
    if(currentState != EntityState::Attack && comboWindowTimer > 0.0f)
    {
        comboWindowTimer -= dt;
    }
    if(comboWindowTimer < 0.0f)
    {
        comboWindowTimer = 0.0f;
        isAttackBuffered = false;
        m_comboIndex = 1;
    }
}

void Player::updateInputDebounce()
{
    if(isJumpPressed && !wasJumpPressed)
    {
        jumpTrigger = true;
    }else
    {
        jumpTrigger = false;
    }
    wasJumpPressed = isJumpPressed;
}

void Player::handleInput(bool left, bool right, bool jump, bool attack)
{
    if(left && !isLeftPressed)
    {
        if(m_gameTime - m_lastLeftPressTime < DOUBLE_CLICK_INTERVALS)
        {
            m_doubleTapDirection = -1;
        }
        m_lastLeftPressTime = m_gameTime;
    }
    if(right && !isRightPressed)
    {
        if(m_gameTime - m_lastRightPressTime < DOUBLE_CLICK_INTERVALS)
        {
            m_doubleTapDirection = 1;
        }
        m_lastRightPressTime = m_gameTime;
    }

    isLeftPressed = left;
    isRightPressed = right;
    isJumpPressed = jump;
    isAttackPressed = attack;
    if(isAttackPressed && !lastAttackPressed)
    {
        isAttackBuffered = true;
    }
    lastAttackPressed = isAttackPressed;
}

// Player movement logic
void Player::handleMove(qreal dt)
{
    if(currentState == EntityState::Casting)
    {
        clampRolePos();
        return;
    }
    if(currentState == EntityState::Attack && m_isDashAttacking)
    {
        updateDashAttack(dt);
        clampRolePos();
        return;
    }
    if(currentState == EntityState::Attack)
    {
        advanceAttack(dt);
        clampRolePos();
        return;
    }

    qreal currentSpeed = myConfig.walkSpeed;
    if(currentState == EntityState::Run)
    {
        currentSpeed = myConfig.runSpeed;
    }
    if(currentState == EntityState::Walk)
    {
        currentSpeed = myConfig.walkSpeed;
    }
    if(currentState == EntityState::Jump)
    {
        currentSpeed = m_airSpeed;
    }
    qreal moveDistance = currentSpeed * dt;

    if(isRightPressed)
    {
        setX(x()+ moveDistance);
        setTransform(QTransform());
    }
    if(isLeftPressed)
    {
        setX(x()- moveDistance);
        setTransform(QTransform::fromScale(-1,1));
    }
    clampRolePos();
}

void Player::advanceAttack(qreal dt)
{
    if (isOnGround) {
        return;
    }
    else
    {
        qreal moveDistance = myConfig.runSpeed * dt;
        bool facingRight = (transform().m11() > 0);
        if (facingRight) {
            if (isRightPressed) {
                setX(x() + moveDistance);
            }
        } else {
            if (isLeftPressed) {
                setX(x() - moveDistance);
            }
        }
        clampRolePos();
        return;
    }
}

void Player::clampRolePos()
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

bool Player::isAttackActive() const
{
    return(currentState == EntityState::Attack && animator.getCurrentFrame() == 1);
}

QRectF Player::getHurtBox() const
{
    qreal bodyWidth = 60;
    qreal bodyHeight = 125;

    qreal left = x() - (bodyWidth/2);
    qreal top = y()- (frameHeight * 0.5);

    return QRectF(left, top, bodyWidth, bodyHeight);
}

QRectF Player::getAttackBox() const
{
    qreal atkWidth = animator.getFrameWidth()* 0.4;
    qreal atkHeight = animator.getFrameHeight()* 0.4;

    // qreal offSetX = animator.getFrameWidth()* 0.1;
    qreal top = y()- (animator.getFrameHeight()*0.4);
    qreal left;
    if(transform().m11() > 0)
    {
        left = x() ;
    }
    else{
        left = x() - atkWidth ;
    }
    return QRectF(left, top, atkWidth, atkHeight);
}

void Player::onHurt(int damage, Entity* attacker)
{
    currentState = EntityState::Hurt;
    qDebug()<<"the"<<myConfig.name <<"was hitted by"
             <<attacker->getName()<<"damage is"<< damage <<"Remaining hp:"<< stats.runtime.hp;
}

void Player::onDeath(int damage, Entity* attacker)
{
    currentState = EntityState::Dead;
    qDebug()<<"the "<<myConfig.name<<"was"<< attacker->getName()<<"killed!"<< "the Fatal damage:"<<damage;
}

void Player::handleAttackEnd()
{
    if(isAttackBuffered && m_comboIndex < maxComboCount)
    {
        startAttack();
        return;
    }

    m_comboIndex = 1;
    isAttackBuffered = false;
    comboWindowTimer = COMBO_WINDOW_TIME;

    if(!isOnGround) {
        currentState = EntityState::Jump;
    } else if(isLeftPressed || isRightPressed) {
        if(m_airSpeed == myConfig.runSpeed)
        {
            currentState = EntityState::Run;
        }else{
            currentState = EntityState::Walk;
        }
    } else {
        currentState = EntityState::Idle;
    }
}

void Player::startAttack()
{
    if(currentState != EntityState::Attack || m_comboIndex > maxComboCount)
    {
        m_comboIndex = 1;
    }else{
        m_comboIndex++;
    }
    currentState = EntityState::Attack;
    isAttackBuffered = false;
    comboWindowTimer = COMBO_WINDOW_TIME;
    playerAttackSfx();
}

void Player::triggerDashAttack()
{
    m_isDashAttacking = true;
    m_dashTimer = DASH_DURATION;
    m_comboIndex = 0;

    currentState = EntityState::Attack;
    isAttackBuffered = false;
    comboWindowTimer = COMBO_WINDOW_TIME;

    soundEventData sfxData;
    sfxData.ownerName = myConfig.name;
    sfxData.actionName = "attack3";
    EventBus::getInstance().publish(EventType::PlaySfx, &sfxData);
}

void Player::updateDashAttack(qreal dt)
{
    if(m_dashTimer > 0)
    {
        m_dashTimer -= dt;
        if(transform().m11() > 0)
        {
            setX(x() + (DASH_SPEED * dt));
        }else{
            setX(x() - (DASH_SPEED * dt));
        }
    }else{
        m_isDashAttacking = false;
    }
    isAttackBuffered = false;
}

void Player::playerAttackSfx()
{
    soundEventData sfxData;
    sfxData.ownerName = myConfig.name;
    sfxData.actionName = "attack" + QString::number(m_comboIndex);
    EventBus::getInstance().publish(EventType::PlaySfx, &sfxData);
}

void Player::updateState()
{
    switch(currentState)
    {
    case EntityState::Dead:
        return;
        break;
    case EntityState::Hurt:
        if(hurtStunTimer <= 0)
        {
            currentState = isOnGround? currentState = EntityState::Idle: currentState = EntityState::Jump;
        }else{
            return;
        }
        break;
    case EntityState::Attack:
        if(m_isDead || isStunned())
        {
            currentState = EntityState::Idle;
            m_comboIndex = 1;
            return;
        }
        if(m_isDashAttacking)
        {
            if(animator.isFinshed())
            {
                m_isDashAttacking = false;
                currentState = EntityState::Idle;
            }
            return;
        }
        if(animator.isFinshed())
        {
            handleAttackEnd();
            return;
        }
        break;
    case EntityState::Casting:
        if(animator.isFinshed())
        {
            m_activeSkill = nullptr;
            currentState = EntityState::Idle;
        }
        break;
    case EntityState::Idle:
        m_airSpeed = myConfig.walkSpeed;
        if(isAttackBuffered)
        {
            startAttack();
            return;
        }
        if(!isOnGround)
        {
            currentState = EntityState::Jump;
        }
        else if(isLeftPressed || isRightPressed)
        {
            currentState = EntityState::Walk;
        }
        break;
    case EntityState::Walk:
        if(isAttackBuffered)
        {
            startAttack();
            return;
        }
        if(!isOnGround)
        {
            currentState = EntityState::Jump;
            m_airSpeed = myConfig.walkSpeed;
            break;
        }
        if(m_doubleTapDirection != 0)
        {
            currentState = EntityState::Run;
            m_runDirection = m_doubleTapDirection;
            m_doubleTapDirection = 0;
        }else if(!isLeftPressed && !isRightPressed)
        {
            currentState = EntityState::Idle;
        }
        break;
    case EntityState::Run:
        if(isAttackBuffered)
        {
            triggerDashAttack();
            return;
        }
        if((m_runDirection ==1 && isLeftPressed) || (m_runDirection == -1 && isRightPressed))
        {
            currentState = EntityState::Idle;
            m_runDirection = 0;
        }
        if(!isOnGround)
        {
            currentState = EntityState::Jump;
            m_airSpeed = myConfig.runSpeed;
        }
        else if(!isLeftPressed && !isRightPressed)
        {
            currentState = EntityState::Idle;
        }
        break;
    case EntityState::Jump:
        if(isAttackBuffered)
        {
            startAttack();
            return;
        }
        if(m_doubleTapDirection != 0)
        {
            m_airSpeed = myConfig.runSpeed;
            m_doubleTapDirection = 0;
        }
        if(isOnGround)
        {
            if(isLeftPressed || isRightPressed)
            {
                if(m_airSpeed == myConfig.runSpeed)
                {
                    currentState = EntityState::Run;
                }else{
                    currentState = EntityState::Walk;
                }
            }
            else{
                currentState = EntityState::Idle;
            }
        }
        break;
    }
}

void Player::heal(int amount)
{
    stats.runtime.hp += amount;
    if(stats.runtime.hp > stats.base.maxHp)
    {
        stats.runtime.hp = stats.base.maxHp;
    }
}

void Player::addExp(int exp)
{

    if(stats.runtime.level >= stats.base.maxLevel)
    {
        stats.runtime.exp = stats.base.maxExp;
        stats.runtime.level = stats.base.maxLevel;
        return;
    }
    stats.runtime.exp += exp;

    while(stats.runtime.exp >= stats.base.maxExp)
    {
        stats.runtime.exp -= stats.base.maxExp;
        ++stats.runtime.level;
        upgradeState();
    }

    if(stats.runtime.level >= stats.base.maxLevel)
    {
        stats.runtime.level = stats.base.maxLevel;
        stats.runtime.exp = stats.base.maxExp;
    }
}

void Player::upgradeState()
{
    stats.base.maxHp = stats.base.maxHp * myConfig.hpGrowth;
    stats.base.maxMp = stats.base.maxMp * myConfig.mpGrowth;
    stats.base.maxExp = stats.base.maxExp * myConfig.expGrowth;
    stats.base.attack += myConfig.attackGrowth;
    stats.base.defense += myConfig.defenseGrowth;

    stats.runtime.hp = stats.base.maxHp;
    stats.runtime.mp = stats.base.maxMp;
    stats.runtime.attack = stats.base.attack;
    stats.runtime.defense = stats.base.defense;
}


void Player::debugTryCastSkill1()
{
    if(currentState == EntityState::Dead ||
        currentState == EntityState::Hurt ||
        currentState == EntityState::Casting) return;

    if(myConfig.SkillSlots.empty()) return;

    Skill* skill = getSkill(myConfig.SkillSlots[0]);
    if(skill == nullptr) return;
    if(!skill->tryCast()) return;

    m_activeSkill = skill;
    currentState = EntityState::Casting;
}