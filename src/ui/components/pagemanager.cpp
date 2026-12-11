#include "pagemanager.h"
#include "eventbus.h"
#include "jsonparser.h"

PageManager::PageManager(QStackedWidget* stackWidget, QObject *parent)
    : QObject{parent},m_stack(stackWidget)
{
    initLevelBgm();
    initPages();
    switchPages();
}

PageManager::~PageManager()
{

}

void PageManager::initLevelBgm()
{
    m_levelBgmMap[QStringLiteral("town_main")] = QStringLiteral(":/assets/audio/bgm/town_main");
    m_levelBgmMap[QStringLiteral("level_1")] = QStringLiteral(":/assets/audio/bgm/level_1");
}

void PageManager::initPages()
{
    JsonParser::getInstance().loadAllConfigs();

    m_mainMenu = new PageMainMenu(m_stack);
    m_selectRole = new PageSelectRole(m_stack);
    m_worldMap = new PageWorldMap(m_stack);
    m_loadWidget = new LoadingWidget(m_stack);

    m_stack->addWidget(m_mainMenu);
    m_stack->addWidget(m_selectRole);
    m_stack->addWidget(m_worldMap);
    m_stack->addWidget(m_loadWidget);

    m_stack->setCurrentWidget(m_mainMenu);

    EventBus::getInstance().publish(EventType::PlayBgm, &m_bgmPath);
}

void PageManager::switchPages()
{
    connect(m_loadWidget, &LoadingWidget::loadingFinished, this, [=](){
        m_stack->setCurrentWidget(m_targetPage);

        GameView* game = qobject_cast<GameView*>(m_targetPage);
        if(game)
        {
            game->startGame();
        }
        if(!m_bgmPath.isEmpty())
        {
            EventBus::getInstance().publish(EventType::PlayBgm, &m_bgmPath);
        }
    });

    connect(m_mainMenu, &PageMainMenu::requestStartGame, this, [=](){
        switchPageWithLoading(m_selectRole);
    });

    connect(m_selectRole, &PageSelectRole::roleConfirmed, this, [=](const QString& roleName){
        m_currentRole = roleName;
        m_worldMap->setSelectedRole(m_currentRole);
        startLevel(QStringLiteral("town_main"));
    });

    connect(m_worldMap, &PageWorldMap::requestReturnToMenu, this, [=](){
        switchPageWithLoading(m_mainMenu);
    });

    connect(m_worldMap, &PageWorldMap::requestEnterLevel, this, [=](const QString& role, const QString& levelId)
    {
        startLevel(levelId);
    });

    connect(m_worldMap, &PageWorldMap::requestReturnToTown, this , &PageManager::returnTown);
}

void PageManager::switchPageWithLoading(QWidget* targetPage)
{
    m_targetPage = targetPage;

    if(targetPage == m_mainMenu) {m_bgmPath = ":/assets/audio/bgm/startGame";}
    if(targetPage == m_selectRole) {m_bgmPath = ":/assets/audio/bgm/startGame";}
    if(targetPage == m_worldMap) {m_bgmPath = ":/assets/audio/bgm/startGame";}

    GameView* targetGame = qobject_cast<GameView*>(targetPage);
    if(targetGame)
    {
        auto bgm = m_levelBgmMap.find(targetGame->getLevelId());
        if(bgm != m_levelBgmMap.end())
        m_bgmPath = bgm->second;
    }

    m_stack->setCurrentWidget(m_loadWidget);
    m_loadWidget->startLoading();
}

void PageManager::startLevel(const QString& levelId)
{
    if(m_currentGameView != nullptr)
    {
        m_stack->removeWidget(m_currentGameView);
        m_currentGameView->deleteLater();
        m_currentGameView = nullptr;
    }
    m_currentGameView = new GameView(m_currentRole,levelId);
    m_stack->addWidget(m_currentGameView);
    // m_stack->setCurrentWidget(m_currentGameView);

    connect(m_currentGameView, &GameView::requestEnterToWorldMap, this, [=](){
        enterToWorldMap();
    });

    switchPageWithLoading(m_currentGameView);
}

void PageManager::enterToWorldMap()
{
    if(m_currentGameView != nullptr)
    {
        m_stack->removeWidget(m_currentGameView);
        m_currentGameView->deleteLater();
        m_currentGameView = nullptr;
    }
    switchPageWithLoading(m_worldMap);
}

void PageManager::returnTown()
{
    startLevel(QStringLiteral("town_main"));
}