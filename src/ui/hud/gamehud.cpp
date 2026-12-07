#include "gamehud.h"
#include <QPainterPath>

GameHud::GameHud(QWidget* parent):QWidget(parent)
{
    this->resize(260,75);
    this->setAttribute(Qt::WA_TranslucentBackground);
    initFont();
    updateStaticHud();
}

void GameHud::initFont()
{
    m_levelFont = QFont("Microsoft Ya Hei", 10, QFont::Bold);
    m_textFont = QFont("Microsoft Ya Hei", 8, QFont::Bold);
    if(!m_textMetrics)
    {
        m_textMetrics = new QFontMetrics(m_textFont);
    }
}

void GameHud::updateStats(const EntityStats& newStats)
{
    bool hpChanged = (m_stats.runtime.hp != newStats.runtime.hp) || (m_stats.base.maxHp != newStats.base.maxHp);
    bool mpChanged = (m_stats.runtime.mp != newStats.runtime.mp) || (m_stats.base.maxMp != newStats.base.maxMp);
    bool expChanged = (m_stats.runtime.exp != newStats.runtime.exp) || (m_stats.base.maxExp != newStats.base.maxExp);
    bool levelChanged = (m_stats.runtime.level != newStats.runtime.level);

    if(!hpChanged && !mpChanged && !expChanged && !levelChanged) return;

    m_stats = newStats;
    if(hpChanged)
    {
        update(hpConfig.x, hpConfig.y, hpConfig.width, hpConfig.height);
    }
    if(mpChanged)
    {
        update(mpConfig.x, mpConfig.y, mpConfig.width, mpConfig.height);
    }
    if(expChanged)
    {
        update(expConfig.x, expConfig.y, expConfig.width, expConfig.height);
    }
    if(levelChanged)
    {
        QString text = QString("Lv.%1").arg(m_stats.runtime.level);
        QRect textRect = m_textMetrics->boundingRect(text);

        textRect.moveLeft(60);
        textRect.moveBottom(73);
        textRect.adjust(-5, -1, 5, 1);
        update(textRect);
    }
}

void GameHud::setAvatar(const QString& imagePath)
{
    if(m_avatar.load(imagePath))
    {
        updateStaticHud();
        update();
    }
}

void GameHud::updateStaticHud()
{
    qreal dpr = devicePixelRatioF();
    m_staticHudPixmap = QPixmap(260 * dpr,75 * dpr);
    m_staticHudPixmap.setDevicePixelRatio(dpr);
    m_staticHudPixmap.fill(Qt::transparent);

    QPainter painter(&m_staticHudPixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    paintBackGround(&painter);
    paintAvatar(&painter);

    paintBarBackground(&painter, hpConfig);
    paintBarBackground(&painter, mpConfig);
    paintBarBackground(&painter, expConfig);
}

void GameHud::paintBarBackground(QPainter* painter, const BarConfig& config)
{
    painter->setPen(Qt::white);
    painter->setBrush(config.bgColor);
    painter->drawRoundedRect(config.x, config.y, config.width, config.height, 3, 3);
}

// Reissue the painting brush event
void GameHud::paintEvent(QPaintEvent* event)
{
    // No interaction of the screen
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if(!m_staticHudPixmap.isNull())
        painter.drawPixmap(0, 0, m_staticHudPixmap);

    paintBarFillAndText(&painter, hpConfig, m_stats.runtime.hp, m_stats.base.maxHp);
    paintBarFillAndText(&painter, mpConfig, m_stats.runtime.mp, m_stats.base.maxMp);
    paintBarFillAndText(&painter, expConfig, m_stats.runtime.exp, m_stats.base.maxExp);

    paintLevelText(&painter);
}

// Render the background frame
void GameHud::paintBackGround(QPainter* painter)
{
    painter->setBrush(QColor(0,0,0,10));
    painter->setPen(Qt::NoPen);
    painter->drawRoundedRect(0,0,260,75,5,5);
}

// Render the player's avatar
void GameHud::paintAvatar(QPainter* painter)
{
    int avatarX = 7;
    int avatarY = 7;
    int avatarSize = 60;

    // Draw the avatar frame and the avatar
    painter->setBrush(QColor(50,50,50));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(avatarX, avatarY, avatarSize, avatarSize);

    if(!m_avatar.isNull())
    {
        QPainterPath path;
        path.addEllipse(avatarX, avatarY, avatarSize, avatarSize);
        painter->setClipPath(path);

        painter->drawPixmap(avatarX, avatarY, avatarSize, avatarSize, m_avatar);
        painter->setClipping(false);
    }
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QColor(218,165,16),2));
    painter->drawEllipse(avatarX, avatarY, avatarSize, avatarSize);
}

// Rendering level text
void  GameHud::paintLevelText(QPainter* painter)
{
    painter->setPen(Qt::white);
    painter->setFont(m_levelFont);
    QString text = QString("Lv.%1").arg(m_stats.runtime.level);

    QRect textRect = m_textMetrics->boundingRect(text);
    textRect.adjust(-5, -1, 5, 1);

    textRect.moveLeft(60);
    textRect.moveBottom(73);
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignBottom, text);
}

// Draw fill bars and text
void GameHud::paintBarFillAndText(QPainter* painter, const BarConfig& config, float currentVal, float maxVal)
{
    int valWidth = config.width * (currentVal/maxVal);
    if(valWidth > 0)
    {
        painter->setBrush(config.fillColor);
        painter->drawRoundedRect(config.x+1, config.y+1, valWidth-1, config.height-2, 3, 3);
    }
    painter->setFont(m_textFont);
    QString text = QString("%1/%2").arg((int)currentVal).arg((int)maxVal);

    int textX = config.x + (config.width - m_textMetrics->horizontalAdvance(text))/2;
    int textY = config.y + (config.height + m_textMetrics->height())/2 - m_textMetrics->descent();

    painter->setPen(Qt::black);
    painter->drawText(textX + 1, textY + 1, text);

    painter->setPen(Qt::white);
    painter->drawText(textX, textY, text);
}