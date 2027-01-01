#include "gameprogress.h"

bool GameProgress::spendMerit(int amount)
{
    if(amount <= 0) return true;
    if(m_merit < amount) return false;
    m_merit -= amount;
    return true;
}

int GameProgress::getSkillLevel(const QString& skillId) const
{
    std::string key = skillId.toStdString();
    auto found = m_skillLevels.find(key);
    if(found == m_skillLevels.end())
    {
        return 0;
    }
    return found->second;
}

void GameProgress::setSkillLevel(const QString& skillId, int level)
{
    std::string key = skillId.toStdString();
    m_skillLevels[key] = level;
}

int GameProgress::getCharacterLevel(const QString& characterName) const
{
    std::string name = characterName.toStdString();
    auto found = m_characterProgress.find(name);
    if(found == m_characterProgress.end())
    {
        return 1;
    }
    return found->second.level;
}

void GameProgress::setCharacterLevel(const QString& characterName, int level)
{
    std::string name = characterName.toStdString();
    m_characterProgress[name].level = level;
}

int GameProgress::getCharacterExp(const QString& characterName) const
{
    std::string name = characterName.toStdString();
    auto found = m_characterProgress.find(name);
    if(found == m_characterProgress.end())
    {
        return 1;
    }
    return found->second.exp;
}

void GameProgress::setCharacterExp(const QString& characterName, int exp)
{
    std::string name = characterName.toStdString();
    m_characterProgress[name].exp = exp;
}

bool GameProgress::tryUpgradeSkill(const QString& skillId, int meritCost, int skillPointCost)
{
    int currentLevel = getSkillLevel(skillId);
    if(currentLevel > MAX_SKILL_LEVEL) return false;
    if(m_merit < meritCost) return false;
    if(m_skillPoint < skillPointCost) return false;
    m_merit -= meritCost;
    m_skillPoint -= skillPointCost;
    m_skillLevels[skillId.toStdString()] = currentLevel + 1;
    return true;
}