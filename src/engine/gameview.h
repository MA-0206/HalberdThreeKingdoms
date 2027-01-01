#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QVBoxLayout>
#include <QTimer>
#include <QElapsedTimer>
#include <QFocusEvent>
#include <QMouseEvent>
#include <QPushButton>
#include <QPropertyAnimation>
#include "world.h"
#include "gamehud.h"
#include "eventbus.h"
#include "floatingtextitem.h"
#include "settingspanel.h"

class QGraphicsRectItem;
class EffectItem;
class SkillBarWidget;
class SkillPageWidget;

class GameView : public QWidget
{
    Q_OBJECT
public:
    explicit GameView(const QString& characterId, const QString& levelId,
                      QWidget *parent = nullptr);
    ~GameView();

    void startGame();
    void pauseGame();
    QString getLevelId() const {return m_levelId;};
protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    bool eventFilter(QObject* watched,QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QGraphicsScene* scene ;
    QGraphicsView* view;
    QGraphicsPixmapItem* mapItem;
    QVBoxLayout* layout;
    QTimer* gameTimer;
    QString m_levelId;

    void init(const QString& characterId, const QString& levelId);
    void initSystems();
    void initViewAppearance();
    void initLayout();
    bool initLevel();
    void initWorld(const QString& characterId, const QString& levelId);
    void initGameHud();


private:
    World* world;
    GameHud* gameHud;
    QElapsedTimer frameTimer;
    std::vector<EventBus::Token> m_eventTokens;
    std::vector<FloatingTextItem*> m_floatingTexts;
    std::vector<EffectItem*> m_activeEffects;

    QWidget* m_bottomCenterButtonBar = nullptr;
    SettingsPanel* m_settingsPanel = nullptr;
    SkillBarWidget* m_skillBarWidget = nullptr;
    SkillPageWidget* m_skillPage = nullptr;

    QPushButton* m_settingButton = nullptr;
    QPropertyAnimation* m_settingsButtonAnim = nullptr;
    QPoint m_settingButtonPos;

    QPushButton* m_skillButton = nullptr;
    QPropertyAnimation* m_skillBtnAnim = nullptr;
    QPoint m_skillButtonBasePos;

    bool isLeftPressed = false;
    bool isRightPressed = false;
    bool isJumpPressed = false;
    bool isAttackPressed = false;

    qreal m_lastCamMaxX = 0.0;
    qreal m_smoothTimer = 0.0;
    bool m_isSmoothCamera = false;
    qreal m_lastCameraX = 0.0;
    qreal m_lastCameraY = 0.0;

    QPushButton* m_enterWorldMapButton = nullptr;
    const int CORNER_BUTTON_MARGIN = 20;
    const int CORNER_BUTTON_SIZE = 110;

    // The smaller the slope, the faster one goes down.
    const qreal SMOOTH_SPEED = -8.0;

    bool m_showHitBoxDebug = false;
    std::vector<QGraphicsRectItem*> m_hitBoxDebugPool;

    SkillKeyInput m_skillKeyInput;

    void initFloatingDamageText();
    FloatingTextItem* acquireFloatingText();
    void updateFloatingTexts(qreal dt);
    void clearFloatingTexts();
    void createPlayerItem();
    void upDateGame();
    void updateCamera(qreal dt);

    void initEnterToWorldMap();
    void positionCornerButton(QPushButton* button);

    void initSettingsPanel();
    void initBottomCenterButtonBar();
    void positionBottomCenterButtonBar();
    void openSettingsPanel();

    void toggleHitBoxDebug();
    void updateHitBoxDebug();

    void processPendingEffects();
    void updateActiveEffects();

    void processPendingProjectiles();

    void initSkillBar();
    void positionSkillBar();
    void onSkillButtonClicked();

    void initSkillPage();
    void openSkillPage();
signals:
    void requestEnterToWorldMap();
};

#endif // GAMEVIEW_H
