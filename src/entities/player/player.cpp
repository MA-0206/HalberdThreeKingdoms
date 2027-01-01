#include "player.h"
#include "eventbus.h"
#include "soundmanager.h"
#include "jsonparser.h"
#include "gameprogress.h"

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

    int savedLevel = GameProgress::getInstance().getCharacterLevel(myConfig.name);
    int savedExp = GameProgress::getInstance().getCharacterExp(myConfig.name);

    stats.base.name   = myConfig.name;
    stats.base.maxHp  = myConfig.baseHp + myConfig.hpGrowth * (savedLevel - 1);
    stats.base.maxMp  = myConfig.baseMp + myConfig.mpGrowth * (savedLevel - 1);
    stats.base.maxExp = myConfig.baseExp + myConfig.baseExp * (savedLevel - 1);
    stats.base.attack = myConfig.baseAttack + myConfig.attackGrowth * (savedLevel - 1);
    stats.base.defense = myConfig.baseDefense + myConfig.defenseGrowth * (savedLevel - 1);

    stats.runtime.name = stats.base.name;
    stats.runtime.level = savedLevel;
    stats.runtime.exp = savedExp;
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
        animator.addAnimation(animName ,(path + animName), cfg.totalFrames,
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
    m_skillSlotStates.resize(myConfig.SkillSlots.size());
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

    if(!isAirBorneCasting())
    {
        applyGravity(dt,jumpTrigger,myConfig.jumpSpeed);
    }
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

void Player::handleInput(bool left, bool right, bool jump, bool attack,
                        const SkillKeyInput& skillInput)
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

    for(size_t slotIndex = 0; slotIndex < m_skillSlotStates.size(); ++slotIndex)
    {
        bool pressed = (slotIndex < skillInput.slotPressed.size())?
                        skillInput.slotPressed[slotIndex] :
                           false;
        SkillSlotState& state = m_skillSlotStates[slotIndex];
        state.isPressed = pressed;
        if(pressed && !state.wasPressed)
        {
            state.isBuffered = true;
        }
        state.wasPressed = pressed;
    }
}

// Player movement logic
void Player::handleMove(qreal dt)
{
    if(currentState == EntityState::Casting)
    {
        if(m_skillDashRemainingDistance > 0.0 && m_skillDashSpeed > 0.0)
        {
            qreal moveThisFrame = m_skillDashSpeed * dt;
            if(moveThisFrame > m_skillDashRemainingDistance)
            {
                moveThisFrame = m_skillDashRemainingDistance;
            }
            setX(x() + moveThisFrame * m_skillDashDirection);
            m_skillDashRemainingDistance -= moveThisFrame;
        }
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
    if(isSuperArmor())
    {
        qDebug()<<"the currentState is superArmor casting continue.";
        qDebug()<<"the"<<myConfig.name <<"was hitted by"
                 <<attacker->getName()<<"damage is"<< damage <<"Remaining hp:"<< stats.runtime.hp;
        return;
    }

    m_activeSkill = nullptr;
    m_skillDashRemainingDistance = 0.0;
    m_skillDashSpeed = 0.0;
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

bool Player::tryCastSkill(int slotIndex)
{
    if(slotIndex < 0 || slotIndex > static_cast<int>(myConfig.SkillSlots.size())) return false;

    QString skillId = myConfig.SkillSlots[slotIndex];
    if(skillId.isEmpty()) return false;
    if(GameProgress::getInstance().getSkillLevel(skillId) < 1) return false;

    Skill* skill = getSkill(skillId);
    if(skill == nullptr) return false;
    if(!skill->tryCast()) return false;

    m_activeSkill = skill;
    currentState = EntityState::Casting;
    initDashState(skill->getConfig());
    if(isAirBorneCasting())
    {
        speedY = 0.0;
    }
    return true;
}

void Player::initDashState(const SkillConfig& config)
{
    if(config.dashDistance <= 0.0)
    {
        m_skillDashRemainingDistance = 0.0;
        m_skillDashSpeed = 0.0;
        m_skillDashDirection = 1;
        return;
    }

    auto animIter = myConfig.animations.find(config.animationName);
    if(animIter == myConfig.animations.end())
    {
        qDebug()<<"Player::initDashState:the animationName find failed:"<<config.animationName;
        m_skillDashRemainingDistance = 0.0;
        m_skillDashSpeed = 0.0;
        return;
    }
    int totalFrames = animIter->second.totalFrames;
    int tickRate = animIter->second.tickRate;

    qreal totalCastDuration = totalFrames * tickRate * 0.016;
    if(totalCastDuration <= 0.0)
    {
        m_skillDashRemainingDistance = 0.0;
        m_skillDashSpeed = 0.0;
        return;
    }

    m_skillDashSpeed = config.dashDistance/totalCastDuration;
    m_skillDashRemainingDistance = config.dashDistance;
    m_skillDashDirection = (transform().m11() > 0) ? 1 : -1;
}

bool Player::checkSkillBufferAndCast()
{
    for(size_t slotIndex = 0; slotIndex < m_skillSlotStates.size(); slotIndex++)
    {
        if(m_skillSlotStates[slotIndex].isBuffered)
        {
            m_skillSlotStates[slotIndex].isBuffered = false;
            if(tryCastSkill(static_cast<int>(slotIndex))) return true;
        }
    }
    return false;
}

void Player::handleCastingEnd()
{
    m_activeSkill = nullptr;
    m_skillDashRemainingDistance = 0.0;
    m_skillDashSpeed = 0.0;

    currentState = EntityState::Idle;
}

bool Player::isAirBorneCasting() const
{
    return currentState == EntityState::Casting
            && m_activeSkill != nullptr
           && m_activeSkill->getConfig().isAirborne;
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
            handleAttackEnd();
        }
        break;
    case EntityState::Idle:
        m_airSpeed = myConfig.walkSpeed;

        if(checkSkillBufferAndCast()) return;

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
        if(checkSkillBufferAndCast()) return;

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
        if(checkSkillBufferAndCast()) return;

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
        if(checkSkillBufferAndCast()) return;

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
        GameProgress::getInstance().setCharacterExp(myConfig.name, stats.runtime.exp);
        GameProgress::getInstance().setCharacterLevel(myConfig.name, stats.runtime.level);
        return;
    }
    stats.runtime.exp += exp;

    while(stats.runtime.exp >= stats.base.maxExp)
    {
        stats.runtime.exp -= stats.base.maxExp;
        ++stats.runtime.level;
        upgradeState();
        GameProgress::getInstance().addSkillPoint(1);
    }

    if(stats.runtime.level >= stats.base.maxLevel)
    {
        stats.runtime.level = stats.base.maxLevel;
        stats.runtime.exp = stats.base.maxExp;
    }
    GameProgress::getInstance().setCharacterExp(myConfig.name, stats.runtime.exp);
    GameProgress::getInstance().setCharacterLevel(myConfig.name, stats.runtime.level);
}

void Player::upgradeState()
{
    stats.base.maxHp += stats.base.maxHp * myConfig.hpGrowth;
    stats.base.maxMp += stats.base.maxMp * myConfig.mpGrowth;
    stats.base.maxExp += stats.base.maxExp * myConfig.expGrowth;
    stats.base.attack += myConfig.attackGrowth;
    stats.base.defense += myConfig.defenseGrowth;

    stats.runtime.hp = stats.base.maxHp;
    stats.runtime.mp = stats.base.maxMp;
    stats.runtime.attack = stats.base.attack;
    stats.runtime.defense = stats.base.defense;
}
