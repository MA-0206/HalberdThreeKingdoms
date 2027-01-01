#ifndef WORLD_H
#define WORLD_H

#include<vector>
#include"player.h"
#include"enemy.h"
#include "HitBox.h"
#include "effectitem.h"
#include "ProjectileConfig.h"

enum class LevelType {
    Battle,
    Town
};

struct SpawnPoint {
    qreal x;
    qreal y;
    qreal delay;
    bool hasSpawned = false;
};

struct WaveConfig {
    std::vector<SpawnPoint> spawnPoints;
};

struct BattleZone {
    QRectF triggerBox;
    qreal lockLeftX;
    qreal lockRightX;

    std::vector<WaveConfig> waves;

    bool isTriggered = false;
    bool isCleared = false;
    int currentWaveIndex = 0;
    qreal waveTimer = 0.0;
    qreal waveIntervalTimer = 0.0;
};

class ProjectileItem;

class World
{
public:
    World(const QString& characterId, const QString& levelId);
    ~World();

    void update(qreal dt, bool left, bool right, bool jump, bool attack, const SkillKeyInput& skillInput);
    void checkCombat();
    void cleanUpDeadEnemies();
    void clearPendingEnemies(){pendingEnemies.clear();}
    void spawnHitBox(const QRectF& box, int attack, Faction faction,
                    Entity* attacker, qreal duration,
                    qreal knockbackSpeed = 0.0, qreal knockbackDuration = 0.0,
                    bool followAttacker = false, qreal followNearEdgeOffset = 0.0,
                    qreal followFarEdgeOffset = 0.0, qreal followCenterYOffset = 0.0,
                    qreal followHeight = 0.0);
    std::vector<Enemy*>& getPendingEnemies(){return pendingEnemies;}
    qreal getCameraMinX() const {return m_cameraMinX;}
    qreal getCameraMaxX() const {return m_cameraMaxX;}
    qreal getGroundY() const {return m_groundY;}
    QString getLevelMapPath() const {return m_levelMapPath;}
    Player* getPlayer()const {return player;}
    LevelType getLevelType() const {return m_levelType;}
    const std::vector<Enemy*>& getEnemies() const {return enemies;}
    const std::vector<HitBox>& getHitBox() const {return m_hitBoxes;}

    const std::vector<EffectSpawnRequest>& getPendingEffect() const {return m_pendingEffects;}
    void clearPendingEffects() {m_pendingEffects.clear();}
    void requestSpawnEffect(const EffectSpawnRequest request) {m_pendingEffects.push_back(request);}

    const std::vector<ProjectileItem*>& getPendingProjectile() const {return m_pendingProjectItems;}
    void clearPendingProjectItem() {m_pendingProjectItems.clear();}
    void spawnProjectileItems(const ProjectileConfig& config, Entity* owner,
                                qreal startX, qreal startY, int direction, qreal damageScale = 1.0);

    Enemy* spawnTestEnemy(qreal x, qreal y);

private:
    Player* player;
    std::vector<Enemy*> enemies;
    std::vector<Enemy*> pendingEnemies;
    std::vector<HitBox> m_hitBoxes;
    std::vector<EffectSpawnRequest> m_pendingEffects;
    std::vector<ProjectileItem*> m_projectileItems;
    std::vector<ProjectileItem*> m_pendingProjectItems;

    LevelType m_levelType = LevelType::Battle;
    QString m_levelMapPath;

    std::vector<BattleZone> m_battleZones;
    int m_currentZoneIndex = -1;

    qreal m_mapTotalWidth = 1000.0;
    qreal m_mapTotalHeight = 0.0;
    qreal m_groundY = 0.0;

    qreal m_cameraMinX = 0.0;;
    qreal m_cameraMaxX = 5000.0;
    qreal m_maxReachedX = 0.0;

    void initPlayer(const QString& characterId);
    void initLevel(const QString& levelId);
    void updateBattleZone(qreal dt);
    void checkZoneTrigger();
    void updateWaveSpawning(qreal dt);
    void checkWaveCleared();
    void preventRollback();
    void playerHurtSfx();
    void updateHitBoxes(qreal dt);
    void updateProjectiles(qreal dt);
};

#endif // WORLD_H
