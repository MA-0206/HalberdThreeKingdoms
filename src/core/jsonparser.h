#ifndef JSONPARSER_H
#define JSONPARSER_H

#include<QString>
#include<map>
#include"player.h"
#include "enemy.h"
#include "world.h"
#include "SkillConfig.h"
#include "ProjectileConfig.h"

struct PortraitConfig {
    QString staticPath;
    QString dynamicPath;
    int totalFrames;
    int rows;
    int cols;
    int tickRate;
};

class JsonParser
{
public:
    static JsonParser& getInstance(){
        static JsonParser instance;
        return instance;}

    void loadAllConfigs();

    CharacterConfig getCharacterConfig(const QString& charId);
    EnemyConfig getEnemyConfig(const QString& charId);
    PortraitConfig getPortraitConfig(const QString& charId);
    SkillConfig getSkillConfig(const QString& charId);
    EffectConfig getEffectConfig(const QString& charId);
    ProjectileConfig getProjectileConfig(const QString& charId);

    void loadLevel(const QString& levelName, QString& outLevelMap, qreal& outMapWidth,qreal& outMapHeight,
                   qreal& outGroundY, std::vector<BattleZone>& outZones, LevelType& outLevelType);
private:
    JsonParser() = default;

    const std::string CHARACTERS_PATH = "configs/characters.json";
    const std::string ENEMIES_PATH = "configs/enemy.json";
    const std::string LEVEL_PATH = "configs/levels/";
    const std::string PORTRAIT_PATH = "configs/ui/selectRole.json";
    const std::string SKILL_PATH = "configs/skills.json";
    const std::string EFFECT_PATH = "configs/effects.json";
    const std::string PROJECTILE_PATH = "configs/projectiles.json";

    void parserCharacterConfig();
    void parserEnemyConfig();
    void parserPortraitConfig();
    void parserSkillConfig();
    void parserEffectConfig();
    void parserProjectileConfig();

    std::map<std::string,CharacterConfig> m_characters;
    std::map<std::string,EnemyConfig> m_enemies;
    std::map<std::string,PortraitConfig> m_portraits;
    std::map<std::string,SkillConfig> m_skills;
    std::map<std::string,EffectConfig> m_effects;
    std::map<std::string,ProjectileConfig> m_projectiles;
};

#endif // JSONPARSER_H
