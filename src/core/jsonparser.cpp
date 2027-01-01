#include "jsonparser.h"
#include "json.hpp"
#include <fstream>
#include <QDebug>

namespace {

void parserLevelMeta(const nlohmann::json& levelJson, QString& outLevelMap, qreal& outMapWidth,
                        qreal& outMapHeight, qreal& outGroundY, LevelType& outLevelType)
{
    outLevelMap = QString::fromStdString(levelJson.value<std::string>("levelMapPath",""));
    outMapWidth = levelJson.value<qreal>("mapWidth",4000.0);
    outMapHeight = levelJson.value<qreal>("mapHeight",400.0);
    outGroundY = levelJson.value<qreal>("groundY", 650.0);

    std::string levelType = levelJson.value<std::string>("levelType", "battle");
    outLevelType = (levelType == "town") ? LevelType::Town : LevelType::Battle;
}

void parserLevelBattleZones(const nlohmann::json& levelJson, qreal& outMapWidth, qreal& outMapHeight,
                           std::vector<BattleZone>& outZones)
{
    outZones.clear();
    if(levelJson.contains("zones") && levelJson["zones"].is_array())
    {
        for(const auto& zonejson : levelJson["zones"])
        {
            BattleZone zone;
            zone.lockLeftX = zonejson.value<qreal>("lockLeftX",0.0);
            zone.lockRightX = zonejson.value<qreal>("lockRightX",outMapWidth);
            qreal triggerX = zonejson.value<qreal>("triggerX",0.0);
            zone.triggerBox = QRectF(triggerX, 0, 50, outMapHeight);

            zone.isTriggered = false;
            zone.isCleared = false;
            zone.currentWaveIndex = 0;
            zone.waveTimer = 0.0;
            zone.waveIntervalTimer = 0.0;

            if(zonejson.contains("waves") && zonejson["waves"].is_array())
            {
                for(const auto& wavejson : zonejson["waves"])
                {
                    WaveConfig wave;
                    for(const auto& spawnjson : wavejson)
                    {
                        SpawnPoint sp;
                        sp.x = spawnjson.value<qreal>("x", 0.0);
                        sp.y = spawnjson.value<qreal>("y", 0.0);
                        sp.delay = spawnjson.value<qreal>("delay",0.0);
                        sp.hasSpawned = false;

                        wave.spawnPoints.push_back(sp);
                    }
                    zone.waves.push_back(wave);
                }
            }
            outZones.push_back(zone);
        }
    }
}

SkillEventType parserEventTypeFromString(const std::string& string)
{
    if(string == "SpawnHitBox") return SkillEventType::SpawnHitBox;
    if(string == "SpawnEffect") return SkillEventType::SpawnEffect;
    if(string == "PlaySfx") return SkillEventType::PlaySfx;
    if(string == "SpawnProjectile") return SkillEventType::SpawnProjectile;

    qDebug()<<"the parserEventTypeFromString parser failed, unkown type:" << QString::fromStdString(string);
    return SkillEventType::PlaySfx;
}

}

void JsonParser::loadLevel(const QString& levelName, QString& outLevelMap, qreal& outMapWidth,qreal& outMapHeight,
                           qreal& outGroundY, std::vector<BattleZone>& outZones, LevelType& outLevelType)
{
    std::ifstream file(LEVEL_PATH + levelName.toStdString() + ".json");
    if(!file.is_open())
    {
        qDebug()<< "the level:" << levelName << "load path open failed";
        return;
    }
    nlohmann::json j;
    file >> j;

    parserLevelMeta(j, outLevelMap, outMapWidth, outMapHeight, outGroundY, outLevelType);
    parserLevelBattleZones(j, outMapWidth, outMapHeight, outZones);

    qDebug()<<"level:" << levelName << "is load successed! the fight area has:"<< outZones.size() ;
}

void JsonParser::loadAllConfigs()
{
    parserPortraitConfig();
    parserCharacterConfig();
    parserEnemyConfig();
    parserSkillConfig();
    parserEffectConfig();
    parserProjectileConfig();
}

void JsonParser::parserCharacterConfig()
{
    std::ifstream file(CHARACTERS_PATH);
    if(!file.is_open())
    {
        qDebug()<<"the characters json path is not open";
        return;
    }
    nlohmann::json j;
    file >> j;

    for(auto& [key,value]: j.items())
    {
        CharacterConfig config;
        config.name = QString::fromStdString(value.value<std::string>("name","unkown"));
        config.avatarPath = QString::fromStdString(value.value<std::string>("avatarPath","unkownPath"));
        config.baseHp = value.value<int>("baseHp",0);
        config.baseMp = value.value<int>("baseMp",0);
        config.baseExp = value.value<int>("baseExp",0);
        config.baseAttack = value.value<int>("baseAttack",0);
        config.baseDefense = value.value<int>("baseDefense",0);
        config.hpGrowth = value.value<qreal>("hpGrowth",0.0);
        config.attackGrowth = value.value<qreal>("attackGrowth",0.0);
        config.defenseGrowth = value.value<qreal>("defenseGrowth",0.0);
        config.hpRegenPerSec = value.value<qreal>("hpRegenPerSec",0.0);
        config.mpGrowth = value.value<qreal>("mpGrowth",0.0);
        config.expGrowth = value.value<qreal>("expGrowth",0.0);
        config.walkSpeed = value.value<qreal>("walkSpeed",0.0);
        config.runSpeed = value.value<qreal>("runSpeed",0.0);
        config.jumpSpeed = value.value<qreal>("jumpSpeed",0.0);

        config.SkillSlots.clear();
        if(value.contains("skillSlots") && value["skillSlots"].is_array())
        {
            for(const auto& slotValue : value["skillSlots"])
            {
                if(slotValue.is_string())
                {
                    config.SkillSlots.push_back(QString::fromStdString(slotValue.get<std::string>()));
                }
            }
        }
        if(value.contains("animations"))
        {
            for(auto& [animName,animData]:value["animations"].items())
            {
                AnimationConfig anim;
                anim.totalFrames = animData.value<int>("totalFrames",1);
                anim.rows = animData.value<int>("rows",1);
                anim.cols = animData.value<int>("cols",1);
                anim.tickRate = animData.value<int>("tickRate",1);

                config.animations[QString::fromStdString(animName)] = anim;
            }
        }
        m_characters[key] = std::move(config);
        qDebug()<< "parserCharacterConfig is successed:" << QString::fromStdString(key);
    }
}

void JsonParser::parserEnemyConfig()
{
    std::ifstream file(ENEMIES_PATH);
    if(!file.is_open())
    {
        qDebug()<< "the enemy json path is not open";
        return;
    }

    nlohmann::json j;
    file >> j;
    for(auto& [key,value]:j.items())
    {
        EnemyConfig config;
        config.name = QString::fromStdString(value.value<std::string>("name","unkown"));
        config.maxHp = value.value<int>("maxHp",0);
        config.expReward = value.value<int>("expReward",0);
        config.meritReward = value.value<int>("meritReward", 0);
        config.attack = value.value<int>("attack",0);
        config.defense = value.value<int>("defense",0);
        config.sightRange = value.value<qreal>("sightRange",0.0);
        config.attackRange = value.value<qreal>("attackRange",0.0);
        config.attackCD = value.value<qreal>("attackCD",0.0);
        config.lostTargetWaitTime = value.value<qreal>("lostTargetWaitTime",0.0);
        config.runSpeed = value.value<qreal>("runSpeed",0.0);
        config.chaseSpeed = value.value<qreal>("chaseSpeed",0.0);
        config.patrolRange = value.value<qreal>("patrolRange",0.0);
        config.patrolMinX = value.value<qreal>("patrolMinX",0.0);
        config.patrolMaxX = value.value<qreal>("patrolMaxX",0.0);

        m_enemies[key] = std::move(config);
        qDebug()<<"parseEnemyConfig is successed:" << QString::fromStdString(key);
    }
}

void JsonParser::parserPortraitConfig()
{
    std::ifstream file(PORTRAIT_PATH);
    if(!file.is_open())
    {
        qDebug()<<"the PORTRAIT_PATH open is failed!";
        return;
    }

    nlohmann::json j;
    file >> j;
    if(j.contains("rolePortraits"))
    {
        for(auto& [key,value]:j["rolePortraits"].items())
        {
            PortraitConfig config;
            config.staticPath = QString::fromStdString(value.value("staticPath","unKownPath"));
            config.dynamicPath = QString::fromStdString(value.value("dynamicPath","unKownPath"));
            config.totalFrames = value.value<int>("totalFrames", 0);
            config.rows = value.value<int>("rows", 0);
            config.cols = value.value<int>("cols", 0);
            config.tickRate = value.value<int>("tickRate", 0);

            m_portraits[key] = std::move(config);
            qDebug()<<"parserPortraitConfig is successed:"<<QString::fromStdString(key);
        }
    }
}

void JsonParser::parserSkillConfig()
{
    std::ifstream file(SKILL_PATH);
    if(!file.is_open())
    {
        qDebug()<<"the SKILL_PATH open failed";
        return;
    }

    nlohmann::json j;
    file >> j;

    for(auto& [skillKey, skillValue] : j.items())
    {
        SkillConfig config;
        config.id = QString::fromStdString(skillKey);
        config.name = QString::fromStdString(skillValue.value<std::string>("name","unkownName"));
        config.description = QString::fromStdString(skillValue.value<std::string>("description",""));
        config.animationName = QString::fromStdString(skillValue.value<std::string>
                                                      ("animationName", "unkownAnimname"));
        config.mpCost = skillValue.value<int>("mpCost",0);
        config.mpCostGrowthPerLevel = skillValue.value<int>("mpCostGrowthPerLevel",0);
        config.coolDown = skillValue.value<qreal>("coolDown",0.0);
        config.isInterruptible = skillValue.value<bool>("isInterruptible",false);
        config.isAirborne = skillValue.value<bool>("isAirborne",false);
        config.dashDistance = skillValue.value<qreal>("dashDistance",0.0);
        config.learnMeritCost = skillValue.value<int>("learnMeritCost",0);
        config.damageGrowthPerLevel = skillValue.value<qreal>("damageGrowthPerLevel",0.0);
        if(skillValue.contains("events") && skillValue["events"].is_array())
        {
            for(const auto& events : skillValue["events"])
            {
                SkillEvent skillEvent;
                skillEvent.frame = events.value<int>("frame",0);
                skillEvent.eventType = parserEventTypeFromString(events.value<std::string>
                                                              ("eventType","unkownType"));

                skillEvent.damageMultiplier = events.value<qreal>("damageMultiplier",0.0);
                skillEvent.hitBoxOffsetX = events.value<qreal>("hitBoxOffsetX",0.0);
                skillEvent.hitBoxOffsetY = events.value<qreal>("hitBoxOffsetY",0.0);
                skillEvent.hitBoxWidth = events.value<qreal>("hitBoxWidth",0.0);
                skillEvent.hitBoxHeight = events.value<qreal>("hitBoxHeight",0.0);
                skillEvent.hitBoxDuration = events.value<qreal>("hitBoxDuration",0.0);
                skillEvent.knockbackSpeed = events.value<qreal>("knockbackSpeed",0.0);
                skillEvent.knockbackDuration = events.value<qreal>("knockbackDuration",0.0);
                skillEvent.hitBoxFollow = events.value<bool>("hitBoxFollow",false);

                skillEvent.effectId = QString::fromStdString(events.value<std::string>("effectId","unkownEffId"));
                skillEvent.effectAttach = events.value<bool>("effectAttach",false);
                skillEvent.effectOffsetX = events.value<qreal>("effectOffsetX",0.0);
                skillEvent.effectOffsetY = events.value<qreal>("effectOffsetY",0.0);

                skillEvent.projectileId = QString::fromStdString(events.value<std::string>("projectileId","unkownProId"));
                skillEvent.projectileOffsetX = events.value<qreal>("projectileOffsetX",0.0);
                skillEvent.projectileOffsetY = events.value<qreal>("projectileOffsetY",0.0);

                skillEvent.sfxName = QString::fromStdString(events.value<std::string>("sfxName","unkownSfxName"));

                config.events.push_back(skillEvent);
            }
        }

        m_skills[skillKey] = std::move(config);
        qDebug()<<"the parserSkillConfig is parser successed:" << QString::fromStdString(skillKey);
    }
}

void JsonParser::parserEffectConfig()
{
    std::ifstream file(EFFECT_PATH);
    if(!file.is_open())
    {
        qDebug()<<"the EFFECT_PATH open failed";
        return;
    }

    nlohmann::json j;
    file >> j;

    for(auto& [effectKey,effectValue] : j.items())
    {
        EffectConfig config;
        config.id = QString::fromStdString(effectKey);
        config.animName = QString::fromStdString(effectValue.value<std::string>("animName", "unkownANIM"));
        config.totalFrames = effectValue.value<int>("totalFrames", 0);
        config.rows = effectValue.value<int>("rows",0);
        config.cols = effectValue.value<int>("cols",0);
        config.tickRate = effectValue.value<int>("tickRate",0);
        config.loop = effectValue.value<bool>("loop", false);
        config.anchor = QString::fromStdString(effectValue.value("anchor","unkownANCHOR"));
        config.zValue = effectValue.value<int>("zValue",0);
        config.scale = effectValue.value<qreal>("scale",0.0);

        m_effects[effectKey] = std::move(config);
        qDebug()<<"parserEffectConfig is sunccessed:"<< QString::fromStdString(effectKey);
    }
}

void JsonParser::parserProjectileConfig()
{
    std::ifstream file(PROJECTILE_PATH);
    if(!file.is_open())
    {
        qDebug()<<"JsonParser::parserProjectileConfig: the file open failed:" <<PROJECTILE_PATH;
        return;
    }

    nlohmann::json j;
    file >> j;
    for(auto& [projectileKey, projectileValue]: j.items())
    {
        ProjectileConfig config;
        config.id = QString::fromStdString(projectileKey);
        config.animName = QString::fromStdString(projectileValue.value<std::string>("animName","unkownAnimName"));
        config.totalFrames = projectileValue.value<int>("totalFrames",0);
        config.rows = projectileValue.value<int>("rows",0);
        config.cols = projectileValue.value<int>("cols",0);
        config.tickRate = projectileValue.value<int>("tickRate",0);
        config.loop = projectileValue.value<bool>("loop",false);
        config.anchor = QString::fromStdString(projectileValue.value<std::string>("anchor","unkownanchor"));
        config.zValue = projectileValue.value<int>("zValue",0);
        config.scale = projectileValue.value<qreal>("scale",0.0);

        config.speed = projectileValue.value<qreal>("speed",0.0);
        config.startMoveFrame = projectileValue.value<int>("startMoveFrame",0);
        config.explodeFrame = projectileValue.value<int>("explodeFrame",0);

        config.hitBoxWidth = projectileValue.value<qreal>("hitBoxWidth",0.0);
        config.hitBoxHeight = projectileValue.value<qreal>("hitBoxHeight",0.0);
        config.hitBoxOffsetX = projectileValue.value<qreal>("hitBoxOffsetX",0.0);
        config.hitBoxOffsetY = projectileValue.value<qreal>("hitBoxOffsetY",0.0);
        config.damageMultiplier = projectileValue.value<qreal>("damageMultiplier",0.0);

        config.knockbackSpeed = projectileValue.value<qreal>("knockbackSpeed",0.0);
        config.knockbackDuration = projectileValue.value<qreal>("knockbackDuration",0.0);

        config.explosionHitBoxWidth = projectileValue.value<qreal>("explosionHitBoxWidth",0.0);
        config.explosionHitBoxHeight = projectileValue.value<qreal>("explosionHitBoxHeight",0.0);
        config.explosionDamageMultiplier = projectileValue.value<qreal>("explosionDamageMultiplier",0.0);

        m_projectiles[projectileKey] = std::move(config);
        qDebug()<<"parserProjectileConfig is sunccessed:"<< QString::fromStdString(projectileKey);
    }
}

CharacterConfig JsonParser::getCharacterConfig(const QString& charId)
{
    std::string id = charId.toStdString();
    if(m_characters.find(id) != m_characters.end())
    {
        qDebug()<< "the characterConfig is successed get:" << charId;
        return m_characters[id];
    }
    qDebug()<< "the characterConfig is not get:" << charId;
    return CharacterConfig();
}

EnemyConfig JsonParser::getEnemyConfig(const QString& charId)
{
    std::string id = charId.toStdString();
    if(m_enemies.find(id) != m_enemies.end())
    {
        qDebug()<< "the characterConfig is successed get:" << charId;
        return m_enemies[id];
    }
    qDebug()<< "the enemyConfig is not get:" << charId;
    return EnemyConfig();
}

PortraitConfig JsonParser::getPortraitConfig(const QString& charId)
{
    // parserPortraitConfig();
    std::string id = charId.toStdString();
    if(m_portraits.find(id) != m_portraits.end())
    {
        qDebug()<<"the portraitConfig is successed get:"<< charId;
        return m_portraits[id];
    }
    qDebug()<< "the portraitConfig is not get:"<< charId;
    return PortraitConfig();
}

SkillConfig JsonParser::getSkillConfig(const QString& charId)
{
    std::string id = charId.toStdString();
    if(m_skills.find(id) != m_skills.end())
    {
        qDebug()<<"getSkillConfig is successed:"<< charId;
        return m_skills[id];
    }
    qDebug()<<"getSkillConfig is get failed"<< charId;
    return SkillConfig();
}

EffectConfig JsonParser::getEffectConfig(const QString& charId)
{
    std::string id = charId.toStdString();
    if(m_effects.find(id) != m_effects.end())
    {
        qDebug()<<"getEffectConfig is parser successed:"<< charId;
        return m_effects[id];
    }
    qDebug()<<"the EffectConfig get failed:"<<charId;
    return EffectConfig();
}

ProjectileConfig JsonParser::getProjectileConfig(const QString& charId)
{
    std::string id = charId.toStdString();
    if(m_projectiles.find(id) != m_projectiles.end())
    {
        qDebug()<<"getProjectileConfig is parser successed:" <<charId;
        return m_projectiles[id];
    }
    qDebug()<<"the getProjectileConfig get failed:"<<charId;
    return ProjectileConfig();
}