#ifndef PLAYER_H
#define PLAYER_H

#include <entity.h>

struct AnimationConfig{
    int totalFrames;
    int rows;
    int cols;
    int tickRate;
};

struct CharacterConfig{
    QString name;
    QString avatarPath;
    qreal baseHp;
    qreal baseMp;
    qreal baseExp;
    qreal hpGrowth;
    qreal hpRegenPerSec;
    qreal mpGrowth;
    qreal expGrowth;
    qreal walkSpeed;
    qreal runSpeed;
    qreal jumpSpeed;
    int baseAttack;
    qreal attackGrowth;
    int baseDefense;
    qreal defenseGrowth;
    std::vector<QString> SkillSlots;
    std::map<QString,AnimationConfig> animations;
};

class Player : public Entity
{
public:
    Player(CharacterConfig& config, QGraphicsItem* parent = nullptr);

    const CharacterConfig& getConfig() const {return myConfig;}
    void update(qreal dt) override;
    bool isAttackActive() const override;
    QRectF getHurtBox() const override;
    QRectF getAttackBox() const override;
    void handleInput(bool left, bool right, bool jump, bool attack);
    void heal(int amount);
    void addExp(int exp);

    void debugTryCastSkill1();

protected:
    void updateState() override;
    void onHurt(int damage, Entity* attacker) override;
    void onDeath(int damage, Entity* attacker) override;

private:
    CharacterConfig myConfig;
    bool isLeftPressed = false;
    bool isRightPressed = false;
    bool isJumpPressed = false;
    bool isAttackPressed = false;
    bool wasJumpPressed = false;
    bool jumpTrigger = false;
    bool isAttackBuffered = false;
    bool lastAttackPressed = false;
    qreal comboWindowTimer = 0.0f;
    const qreal COMBO_WINDOW_TIME = 0.8f;
    qreal m_dashTimer = 0.0f;
    const qreal DASH_DURATION = 0.2f;
    const qreal DASH_SPEED = 600.0f;
    qreal m_lastLeftPressTime = -1.0;
    qreal m_lastRightPressTime = -1.0;
    const qreal DOUBLE_CLICK_INTERVALS = 0.3;
    qreal m_gameTime = 0.0;
    int m_doubleTapDirection = 0;
    int m_runDirection = 0;
    qreal m_airSpeed = 0.0;

    void loadPlayerAssets();
    void initStats();
    void initSkills();
    void resetAttack(qreal dt);
    void startAttack();
    void handleAttackEnd();
    void handleMove(qreal dt);
    void clampRolePos();
    void advanceAttack(qreal dt);
    void upgradeState();
    void updateInputDebounce();
    void triggerDashAttack();
    void updateDashAttack(qreal dt);
    void playerAttackSfx();

};

#endif // PLAYER_H
