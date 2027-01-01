#include "gameview.h"
#include "jsonparser.h"
#include "HitBox.h"
#include "effectitem.h"
#include "projectileitem.h"
#include "skillbarwidget.h"
#include "skillpagewidget.h"
#include <QMessageBox>
#include <qevent.h>
#include <QGraphicsRectItem>

GameView::GameView(const QString& characterId, const QString& levelId,
                   QWidget *parent): QWidget{parent}, m_levelId(levelId)
{
    init(characterId, levelId);

}

GameView::~GameView()
{
    for(auto token : m_eventTokens)
    {
        EventBus::getInstance().unsubscribe(EventType::ShowDamageText, token);
    }
    m_eventTokens.clear();

    if(gameTimer && gameTimer->isActive())
    {
        gameTimer->stop();
    }

    clearFloatingTexts();
    delete world;
    world = nullptr;
}

void GameView::init(const QString& characterId, const QString& levelId)
{
    JsonParser::getInstance().loadAllConfigs();
    this->setAttribute(Qt::WA_InputMethodEnabled,false);
    initSystems();
    initViewAppearance();
    initLayout();
    initWorld(characterId,levelId);
    if(initLevel() == false)
    {
        QMessageBox::critical(this,"ERROR","the map sources is loading failed!");
        return;
    }
    initFloatingDamageText();
    initEnterToWorldMap();
    initSettingsPanel();
    initBottomCenterButtonBar();
    initSkillBar();
    initSkillPage();
}

// Initialization interface resources
void GameView::initSystems()
{
    scene = new QGraphicsScene(this);
    view = new QGraphicsView(scene,this);
    layout = new QVBoxLayout(this);
    gameTimer = new QTimer(this);
    connect(gameTimer,&QTimer::timeout,this,&GameView::upDateGame);
    // gameTimer->start(16);
}

// Remove the border and hide the scrollbar
void GameView::initViewAppearance()
{
    view->setStyleSheet("border:none;");
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // Reduce lagging
    view->setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    view->setOptimizationFlags(QGraphicsView::DontSavePainterState | QGraphicsView::DontAdjustForAntialiasing);

    view->setAlignment(Qt::AlignLeft|Qt::AlignTop);

    view->setInteractive(false);
    view->setFocusPolicy(Qt::NoFocus);
    this->setFocusPolicy(Qt::StrongFocus);
    view->installEventFilter(this);
}

// Use the layout to fill the window with the camera
void GameView::initLayout()
{
    layout->addWidget(view);
    layout->setContentsMargins(0,0,0,0);
}

void GameView::upDateGame()
{
    if(!this->isActiveWindow())
    {
        isLeftPressed = false;
        isRightPressed = false;
    }
    qreal dt = frameTimer.restart()/1000.0;
    if(dt > 0.05)
    {
        dt = 0.05;
    }

    QElapsedTimer profiler;
    profiler.start();

    world->update(dt, isLeftPressed, isRightPressed, isJumpPressed, isAttackPressed, m_skillKeyInput);
    qint64 timeWorld = profiler.restart();

    auto& newEnemies = world->getPendingEnemies();
    for(Enemy* e:newEnemies)
    {
        scene->addItem(e);
    }
    world->clearPendingEnemies();
    qint64 timeAddItem = profiler.restart();

    processPendingEffects();
    updateActiveEffects();
    processPendingProjectiles();
    updateCamera(dt);
    updateFloatingTexts(dt);
    updateHitBoxDebug();
    if(m_skillBarWidget)
    {
        m_skillBarWidget->refresh();
    }
    gameHud->updateStats(world->getPlayer()->getStats());

    qint64 totalTime = timeWorld;
    if(totalTime > 16 || timeWorld >4 )
    {
        qDebug()<< "卡顿分析->总：" << totalTime << "ms | world逻辑:" << timeWorld <<"ms";
    }
}

// Turn the image into a physical object on stage
bool GameView::initLevel()
{
    QString mapPath = world->getLevelMapPath();
    if(mapPath.isEmpty())
    {
        qDebug()<<"the levelMapPath is error,please check the level map path";
        return false;
    }
    QPixmap mapPixmap(mapPath);
    if(mapPixmap.isNull())
    {
        qDebug()<<"the level map image is loading failed";
        return false;
    }

    mapItem = new QGraphicsPixmapItem(mapPixmap);
    mapItem->setPos(0,0);
    mapItem->setZValue(-1);
    scene->addItem(mapItem);
    scene->setSceneRect(0,0,mapPixmap.width(),mapPixmap.height());
    return true;
}

// Initialize the world and render
void GameView::initWorld(const QString& characterId, const QString& levelId)
{
    world = new World(characterId, levelId);
    scene->addItem(world->getPlayer());
    view->centerOn(world->getPlayer());

    const auto& skillSlots = world->getPlayer()->getConfig().SkillSlots;
    m_skillKeyInput.slotPressed.resize(skillSlots.size(), false);

    gameHud = new GameHud(this);
    initGameHud();
    gameHud->setAvatar(world->getPlayer()->getConfig().avatarPath);
}

void GameView::initFloatingDamageText()
{
    auto token = EventBus::getInstance().subscribe(EventType::ShowDamageText,[this](void* data){
        if(!data) return;
        DamageEventData* dmgData = static_cast<DamageEventData*>(data);

        QColor color = dmgData->isPlayerHurt ? Qt::white : QColor(255,215,0);

        FloatingTextItem* textItem = acquireFloatingText();
        textItem->start(
            QString::number(dmgData->damage),
            dmgData->x,
            dmgData->y,
            color
            );
    });
    m_eventTokens.push_back(token);
}

FloatingTextItem* GameView::acquireFloatingText()
{
    for(FloatingTextItem* floating : m_floatingTexts)
    {
        if(!floating->isActive())
            return floating;
    }

    FloatingTextItem* floatText = new FloatingTextItem();
    scene->addItem(floatText);
    m_floatingTexts.push_back(floatText);
    return floatText;
}

void GameView::updateFloatingTexts(qreal dt)
{
    for(FloatingTextItem* floating : m_floatingTexts)
    {
        floating->updateAnimation(dt);
    }
}

void GameView::clearFloatingTexts()
{
    for(FloatingTextItem* floating : m_floatingTexts)
    {
        scene->removeItem(floating);
        delete floating;
    }
    m_floatingTexts.clear();
}

void GameView::initEnterToWorldMap()
{
    if(world->getLevelType()!= LevelType::Town) return;

    m_enterWorldMapButton = new QPushButton(this);
    m_enterWorldMapButton->setFixedSize(CORNER_BUTTON_SIZE, CORNER_BUTTON_SIZE);
    m_enterWorldMapButton->setCursor(Qt::PointingHandCursor);
    m_enterWorldMapButton->setStyleSheet(
        "QPushButton { border-image:url(:/assets/images/ui/buttons/selectLevel);}"
        "QPushButton:hover { border-image:url(:/assets/images/ui/buttons/selectLevel_hover);}"
        );

    connect(m_enterWorldMapButton, &QPushButton::clicked, this, &GameView::requestEnterToWorldMap);
    positionCornerButton(m_enterWorldMapButton);
    m_enterWorldMapButton->raise();
}

void GameView::positionCornerButton(QPushButton* button)
{
    if(!button) return;
    int buttonX = width() - button->width() - CORNER_BUTTON_MARGIN;
    int buttonY = height() - button->height() - CORNER_BUTTON_MARGIN;
        button->move(buttonX, buttonY);
}

// Initialize the health bar system
void GameView::initGameHud()
{
    gameHud->move(10,10);
    gameHud->raise();
    gameHud->show();
    gameHud->updateStats(world->getPlayer()->getStats());
}

void GameView::initSettingsPanel()
{
    m_settingsPanel = new SettingsPanel(this);

    connect(m_settingsPanel, &SettingsPanel::opened, this, &GameView::pauseGame);
    connect(m_settingsPanel, &SettingsPanel::closed, this, &GameView::startGame);
    connect(m_settingsPanel, &SettingsPanel::returnToMapRequested, this, &GameView::requestEnterToWorldMap);
}

void GameView::initBottomCenterButtonBar()
{
    m_bottomCenterButtonBar = new QWidget(this);
    m_bottomCenterButtonBar->setFixedSize(200, 60);

    const int buttonSize = 50;
    const int spacing = 20;
    const int totalWidth = buttonSize * 2 + spacing;
    int startX = (m_bottomCenterButtonBar->width() - totalWidth)/2;
    int startY = (m_bottomCenterButtonBar->height() - buttonSize)/2;

    m_skillButton = new QPushButton(m_bottomCenterButtonBar);
    m_skillButton->setFixedSize(buttonSize, buttonSize);
    m_skillButton->setCursor(Qt::PointingHandCursor);
    m_skillButton->setStyleSheet(
        "QPushButton {border-image:url(:/assets/images/ui/buttons/level_skill);}"
        );
    m_skillButton->installEventFilter(this);
    connect(m_skillButton, &QPushButton::clicked, this, &GameView::onSkillButtonClicked);

    m_skillBtnAnim = new QPropertyAnimation(m_skillButton, "pos", this);
    m_skillBtnAnim->setDuration(150);
    m_skillBtnAnim->setEasingCurve(QEasingCurve::OutQuad);

    m_skillButtonBasePos = QPoint(startX, startY);
    m_skillButton->move(m_skillButtonBasePos);


    m_settingButton = new QPushButton(m_bottomCenterButtonBar);
    m_settingButton->setFixedSize(buttonSize, buttonSize);
    m_settingButton->setCursor(Qt::PointingHandCursor);
    m_settingButton->setStyleSheet(
        "QPushButton {border-image:url(:/assets/images/ui/buttons/level_setting);}"
        );
    m_settingButton->installEventFilter(this);
    connect(m_settingButton, &QPushButton::clicked, this, &GameView::openSettingsPanel);

    m_settingsButtonAnim = new QPropertyAnimation(m_settingButton, "pos", this);
    m_settingsButtonAnim->setDuration(150);
    m_settingsButtonAnim->setEasingCurve(QEasingCurve::OutQuad);

    m_settingButtonPos = QPoint(startX + buttonSize + spacing, startY);
    m_settingButton->move(m_settingButtonPos);
    positionBottomCenterButtonBar();
}

void GameView::positionBottomCenterButtonBar()
{
    if(!m_bottomCenterButtonBar) return;

    int barX = (width() - m_bottomCenterButtonBar->width())/2;
    int barY = height() - m_bottomCenterButtonBar->height() - 15;

    m_bottomCenterButtonBar->move(barX, barY);
    m_bottomCenterButtonBar->raise();
}

void GameView::initSkillBar()
{
    m_skillBarWidget = new SkillBarWidget(world->getPlayer(), this);
    m_skillBarWidget->show();
    m_skillBarWidget->raise();
    positionSkillBar();
}

void GameView::positionSkillBar()
{
    if(m_skillBarWidget == nullptr) return;
    const int slotCount = static_cast<int>(world->getPlayer()->getConfig().SkillSlots.size());
    const int barWidth = 20 *2 + slotCount * 60 +(slotCount - 1)* 10 + 18;
    const int barHeight = 20*2 + 60 + 18;

    const int barX = 0;
    const int barY = height() - barHeight;
    m_skillBarWidget->setGeometry(barX, barY, barWidth, barHeight);
}

void GameView::initSkillPage()
{
    m_skillPage = new SkillPageWidget(world->getPlayer(), this);
    m_skillPage->setGeometry(rect());

    connect(m_skillPage, &SkillPageWidget::closed, this, [this](){
        startGame();
        if(m_skillBarWidget != nullptr)
        {
            m_skillBarWidget->refresh();
        }
    });
}

void GameView::openSkillPage()
{
    if(m_skillPage != nullptr)
    {
        pauseGame();
        m_skillPage->showPage();
    }
}

void GameView::onSkillButtonClicked()
{
    openSkillPage();
}

void GameView::openSettingsPanel()
{
    if(m_settingsPanel)
    {
        m_settingsPanel->showPanel();
    }
}

void GameView::startGame()
{
    if(gameTimer && !gameTimer->isActive())
    {
        frameTimer.restart();
        gameTimer->start(16);
    }
}

void GameView::pauseGame()
{
    if(gameTimer && gameTimer->isActive())
    {
        gameTimer->stop();
    }
}

void GameView::processPendingEffects()
{
    const std::vector<EffectSpawnRequest>& pendingEffects = world->getPendingEffect();
    for(const EffectSpawnRequest& request : pendingEffects)
    {
        EffectConfig config = JsonParser::getInstance().getEffectConfig(request.effectId);
        if(config.id.isEmpty())
        {
            qDebug()<<"GameView:processPendingEffects:effect config not found" <<  request.effectId;
            continue;
        }
        EffectItem* effect = new EffectItem(config);
        if(request.attach && request.attachEntity != nullptr)
        {
            effect->setPos(request.x, request.y);
            effect->setParentItem(request.attachEntity);
        }else{
            effect->setPos(request.x, request.y);
            scene->addItem(effect);
        }
        m_activeEffects.push_back(effect);
    }
    world->clearPendingEffects();
}

void GameView::updateActiveEffects()
{
    for(auto iter = m_activeEffects.begin(); iter != m_activeEffects.end();)
    {
        EffectItem* effect = *iter;
        effect->tick();

        if(effect->isFinished())
        {
            delete effect;
            iter = m_activeEffects.erase(iter);
        }else{
            ++iter;
        }
    }
}

void GameView::processPendingProjectiles()
{
    const std::vector<ProjectileItem*>& projectile = world->getPendingProjectile();
    for(ProjectileItem* p : projectile)
    {
        scene->addItem(p);
    }
    world->clearPendingProjectItem();
}

void GameView::updateCamera(qreal dt)
{
    qreal targetX = world->getPlayer()->x();
    qreal targetY = world->getPlayer()->y();

    qreal halfScreen = view->width()/2;

    qreal camMinX = world->getCameraMinX();
    qreal camMaxX = world->getCameraMaxX();

    qreal minCenter = camMinX + halfScreen;
    qreal maxCenter = camMaxX - halfScreen;

    if(minCenter > maxCenter)
    {
        targetX = (minCenter + maxCenter)/2.0;
    }else{
        targetX = std::clamp(targetX, minCenter, maxCenter);
    }

    if(m_lastCamMaxX < camMaxX)
    {
        m_isSmoothCamera = true;
        m_smoothTimer = 0.0;
    }
    m_lastCamMaxX = camMaxX;

    if(m_isSmoothCamera)
    {
        m_smoothTimer += dt;
        if(m_smoothTimer > 0.8)
        {
            m_isSmoothCamera = false;
            view->centerOn(targetX,targetY);
        }else{
            qreal currentCamX = view->mapToScene(view->viewport()->rect().center()).x();
            qreal lerpFactor = 1.0 - std::exp(SMOOTH_SPEED * dt);
            qreal nextX = currentCamX +  (targetX - currentCamX) * lerpFactor;
            view->centerOn(nextX, targetY);
        }
    }else{
    view->centerOn(targetX, targetY);
    }
}

void GameView::keyPressEvent(QKeyEvent* event)
{
    if(event->key() == Qt::Key_F1)
    {
        toggleHitBoxDebug();
        return;
    }

    // if(event->isAutoRepeat()) return;
    if(event->key()== Qt::Key_A || event->key()== Qt::Key_Left)
    {
        isLeftPressed = true;
        // qDebug()<<"isLeftPressed=true";
    }
    if(event->key()== Qt::Key_D || event->key()== Qt::Key_Right)
    {
        isRightPressed = true;
        // qDebug()<<"isRightPressed=true";
    }
    if(event->key()== Qt::Key_K || event->key()== Qt::Key_2)
    {
        isJumpPressed = true;
        // qDebug()<<"isJumpPressed = true";
    }
    if(event->key()== Qt::Key_J || event->key()== Qt::Key_1)
    {
        isAttackPressed = true;
        // qDebug()<<"is AttackPressed =true";
    }
    if(event->key() == Qt::Key_Y && m_skillKeyInput.slotPressed.size() > 0)
    {
        m_skillKeyInput.slotPressed[0] = true;
    }
    if(event->key() == Qt::Key_U && m_skillKeyInput.slotPressed.size() > 1)
    {
        m_skillKeyInput.slotPressed[1] = true;
    }
    if(event->key()== Qt::Key_H)
        world->getPlayer()->takeDamage(10, world->getPlayer());
    if(event->key()== Qt::Key_B)
        world->getPlayer()->restoreMp(20);
}

void GameView::keyReleaseEvent(QKeyEvent* event)
{
    if(event->key()== Qt::Key_A || event->key()== Qt::Key_Left)
    {
        isLeftPressed = false;
        // qDebug()<<"isLeftPressed = false";
    }
    if(event->key()== Qt::Key_D || event->key()== Qt::Key_Right)
    {
        isRightPressed = false;
        // qDebug()<<"isRightPressed = false";

    }
    if(event->key()== Qt::Key_K || event->key()== Qt::Key_2)
    {
        isJumpPressed = false;
        // qDebug()<<"isJumpPressed is false";
    }
    if(event->key()== Qt::Key_J || event->key()== Qt::Key_1)
    {
        isAttackPressed = false;
        // qDebug()<<"is AttackPressed = false";
    }
    if(event->key() == Qt::Key_Y && m_skillKeyInput.slotPressed.size() > 0)
    {
        m_skillKeyInput.slotPressed[0] = false;
    }
    if(event->key() == Qt::Key_U && m_skillKeyInput.slotPressed.size() > 1)
    {
        m_skillKeyInput.slotPressed[1] = false;
    }
}

void GameView::toggleHitBoxDebug()
{
    m_showHitBoxDebug = !m_showHitBoxDebug;

    if(!m_showHitBoxDebug)
    {
        for(QGraphicsRectItem* debugRect : m_hitBoxDebugPool)
        {
            debugRect->setVisible(false);
        }
    }
}

void GameView::updateHitBoxDebug()
{
    if(world == nullptr) return;

    if(world->getPlayer())
    {
        world->getPlayer()->setDebugBoxesVisible(m_showHitBoxDebug);
    }
    for(auto* enemy : world->getEnemies())
    {
        enemy->setDebugBoxesVisible(m_showHitBoxDebug);
    }

    if(!m_showHitBoxDebug) return;

    const std::vector<HitBox>& boxes = world->getHitBox();
    const int boxCount = static_cast<int>(boxes.size());

    while(static_cast<int>(m_hitBoxDebugPool.size()) < boxCount)
    {
        QGraphicsRectItem* debugRect = new QGraphicsRectItem();
        debugRect->setPen(QPen(Qt::magenta, 2));
        debugRect->setBrush(Qt::NoBrush);
        debugRect->setZValue(150);
        debugRect->setVisible(false);
        scene->addItem(debugRect);
        m_hitBoxDebugPool.push_back(debugRect);
    }

    for(int index = 0; index < static_cast<int>(m_hitBoxDebugPool.size()); ++index)
    {
        QGraphicsRectItem* debugRect = m_hitBoxDebugPool[index];
        if(index < boxCount)
        {
            debugRect->setRect(boxes[index].box);
            debugRect->setVisible(true);
        }else{
            debugRect->setVisible(false);
        }
    }
}

// Window focus loss handling
void GameView::focusOutEvent(QFocusEvent* event)
{
    isLeftPressed = false;
    isRightPressed = false;

    QWidget::focusOutEvent(event);
}

void GameView::changeEvent(QEvent* event)
{
    if(event->type()== QEvent::ActivationChange)
    {
        if(this->isActiveWindow())
        {
            this->setFocus();
        }
    }
    QWidget::changeEvent(event);
}

void GameView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    positionCornerButton(m_enterWorldMapButton);
    positionBottomCenterButtonBar();
    positionSkillBar();
    if(m_settingsPanel)
    {
        m_settingsPanel->setGeometry(rect());
    }
    if(m_skillPage)
    {
        m_skillPage->setGeometry(rect());
    }
}

bool GameView::eventFilter(QObject* watched,QEvent* event)
{
    if(watched == m_settingButton)
    {
        if(event->type() == QEvent::Enter)
        {
            m_settingsButtonAnim->stop();
            m_settingsButtonAnim->setEndValue(m_settingButtonPos - QPoint(0, 5));
            m_settingsButtonAnim->start();
        }else if(event->type() == QEvent::Leave)
        {
            m_settingsButtonAnim->stop();
            m_settingsButtonAnim->setEndValue(m_settingButtonPos);
            m_settingsButtonAnim->start();
        }
    }
    if(watched == m_skillButton)
    {
        if(event->type() == QEvent::Enter)
        {
            m_skillBtnAnim->stop();
            m_skillBtnAnim->setEndValue(m_skillButtonBasePos - QPoint(0, 5));
            m_skillBtnAnim->start();
        }else if(event->type() == QEvent::Leave)
        {
            m_skillBtnAnim->stop();
            m_skillBtnAnim->setEndValue(m_skillButtonBasePos);
            m_skillBtnAnim->start();
        }
    }

    if(watched == view && event->type()== QEvent::MouseButtonPress)
    {
        this->setFocus();
    }

    return QWidget::eventFilter(watched,event);
}
