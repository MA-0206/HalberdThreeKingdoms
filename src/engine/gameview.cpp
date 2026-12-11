#include "gameview.h"
#include "jsonparser.h"
#include <QMessageBox>
#include <qevent.h>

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

    world->update(dt, isLeftPressed, isRightPressed, isJumpPressed, isAttackPressed);
    qint64 timeWorld = profiler.restart();

    auto& newEnemies = world->getPendingEnemies();
    for(Enemy* e:newEnemies)
    {
        scene->addItem(e);
    }
    world->clearPendingEnemies();
    qint64 timeAddItem = profiler.restart();

    updateCamera(dt);
    qint64 timeCamera = profiler.restart();

    updateFloatingTexts(dt);
    qint64 timeFloat = profiler.restart();

    gameHud->updateStats(world->getPlayer()->getStats());
    qint64 timeHud = profiler.restart();

    qint64 totalTime = timeWorld + timeAddItem + timeCamera + timeHud;
    if(totalTime > 16 || timeWorld >4 || timeAddItem > 4 || timeCamera >4 || timeHud >4)
    {
        qDebug()<< "卡顿分析->总：" << totalTime << "ms | world逻辑:" << timeWorld <<"ms, 加怪："
                 << timeAddItem  << "ms, 摄像机："<< timeCamera <<"ms, Float:" << timeFloat <<"ms, hud:" <<timeHud <<"ms";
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

void GameView::startGame()
{
    if(!gameTimer->isActive())
    {
        frameTimer.restart();
        gameTimer->start(16);
    }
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
    if(event->key()== Qt::Key_H)
        world->getPlayer()->takeDamage(10, world->getPlayer());
    if(event->key()== Qt::Key_B)
        world->getPlayer()->deleteMagic(20);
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
}

bool GameView::eventFilter(QObject* watched,QEvent* event)
{
    if(watched == view && event->type()== QEvent::MouseButtonPress)
    {
        this->setFocus();
    }

    return QWidget::eventFilter(watched,event);
}
