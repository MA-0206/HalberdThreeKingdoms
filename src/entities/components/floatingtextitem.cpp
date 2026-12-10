#include "floatingtextitem.h"
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

FloatingTextItem::FloatingTextItem(QGraphicsItem* parent):QGraphicsItem(parent)
{
    setZValue(200);
    setVisible(false);
    setOpacity(1.0);
}

void FloatingTextItem::start(const QString& text, qreal startX, qreal startY, QColor color)
{
    buildRenderedPixmap(text, color);
    m_startY = startY - INITIAL_Y_OFFSET;
    setPos(startX - (m_bounds.width()/2), m_startY);

    m_elapsedTime = 0.0;
    m_active = true;
    setOpacity(1.0);
    setVisible(true);
    update();
}

void FloatingTextItem::buildRenderedPixmap(const QString& text, QColor color)
{
    QFont font = QFont("Arial Black", 16, QFont::Bold);
    font.setItalic(true);

    QFontMetricsF fontMetrics(font);
    QRectF textRect = fontMetrics.boundingRect(text);

    int pixmapWidth = static_cast<int>(std::ceil(textRect.width())) + OUTLINE_MARGIN * 2;
    int pixmapHeight = static_cast<int>(std::ceil(textRect.height())) + OUTLINE_MARGIN * 2;

    QPixmap pixmap(pixmapWidth, pixmapHeight);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    QPainterPath textPath;
    textPath.addText(OUTLINE_MARGIN - textRect.left(), OUTLINE_MARGIN - textRect.top(), font, text);

    QPen pen(Qt::black, OUTLINE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(textPath);

    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawPath(textPath);
    painter.end();

    m_renderedPixmap = pixmap;
    m_bounds = QRectF(0, 0, pixmapWidth, pixmapHeight);
}

void FloatingTextItem::updateAnimation(qreal dt)
{
    if(!m_active) return;

    m_elapsedTime += dt;
    if(m_elapsedTime > ANIMATION_DURATION)
    {
        m_active = false;
        setVisible(false);
        return;
    }
    qreal progress = m_elapsedTime/ANIMATION_DURATION;
    qreal moveProgress = 1.0 - std::pow(1.0 - progress, 3.0);
    setY(m_startY - LIFT_DISTANCE * moveProgress);

    qreal fadeProgress = progress * progress * progress;
    setOpacity(1.0 - fadeProgress);
}

// void FloatingTextItem::init(const QString&text, qreal startX, qreal startY, QColor color)
// {
//     m_font = QFont("Arial Black", 16, QFont::Bold);
//     m_font.setItalic(true);

//     QFontMetricsF fm(m_font);
//     m_bounds = fm.boundingRect(m_text);

//     setPos(startX, startY);
//     setZValue(200);

//     playAnimation();
// }

QRectF FloatingTextItem::boundingRect() const
{
    return m_bounds;
}

void FloatingTextItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->drawPixmap(0, 0,m_renderedPixmap);
}

// void FloatingTextItem::playAnimation()
// {
//     QParallelAnimationGroup* group = new QParallelAnimationGroup(this);

//     // Ascend upwards
//     QPropertyAnimation* moveAnim = new QPropertyAnimation(this, "y");
//     moveAnim->setDuration(1000);
//     moveAnim->setStartValue(y() - 170);
//     moveAnim->setEndValue(y() - 200);
//     moveAnim->setEasingCurve(QEasingCurve::OutCubic);
//     group->addAnimation(moveAnim);

//     // Transparency gradually fades away
//     QPropertyAnimation* fadeAnim = new QPropertyAnimation(this, "opacity");
//     fadeAnim->setDuration(1000);
//     fadeAnim->setStartValue(1.0);
//     fadeAnim->setEndValue(0.0);
//     fadeAnim->setEasingCurve(QEasingCurve::InCubic);
//     group->addAnimation(fadeAnim);

//     connect(group, &QParallelAnimationGroup::finished, this, &FloatingTextItem::deleteLater);
//     group->start();
// }