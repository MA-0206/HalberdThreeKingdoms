#ifndef GAMEPROGRESS_H
#define GAMEPROGRESS_H

#include <QString>
#include <map>

struct CharacterProgress {
    int level = 1;
    int exp = 0;
};

class GameProgress
{
public:
static GameProgress& getInstance(){
    static GameProgress instance;
    return instance;}

    static const int MAX_SKILL_LEVEL = 5;

    void addMerit(int amount) {m_merit += amount;}
    void addSkillPoint(int amount) {m_skillPoint += amount;}
    bool spendMerit(int amount);
    int getMerit() const {return m_merit;}
    int getSkillPoint() const {return m_skillPoint;}
    int getSkillLevel(const QString& skillId) const;
    void setSkillLevel(const QString& skillId, int level);

    int getCharacterLevel(const QString& characterName) const;
    void setCharacterLevel(const QString& characterName, int level);
    int getCharacterExp(const QString& characterName) const;
    void setCharacterExp(const QString& characterName, int exp);

    bool tryUpgradeSkill(const QString& skillId, int meritCost, int skillPointCost);

    void DebugAddMerit(int amount) {m_merit += amount;}
    void DebugAddSkillPoint(int amount) {m_skillPoint += amount;}
private:
    GameProgress() = default;

    int m_merit = 5000;
    int m_skillPoint = 50;
    std::map<std::string,int> m_skillLevels;
    std::map<std::string, CharacterProgress> m_characterProgress;
};

#endif // GAMEPROGRESS_H
