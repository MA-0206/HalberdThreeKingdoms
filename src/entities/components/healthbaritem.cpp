#include "healthbaritem.h"

HealthBarItem::HealthBarItem(QGraphicsItem* parent):QGraphicsItem(parent),m_ratio(1.0)
{
    setZValue(100);
}

void HealthBarItem::setRatio(qreal ratio)
{
    m_ratio = std::clamp(ratio, 0.0, 1.0);
    update();
}

QRectF HealthBarItem::boundingRect() const
{
    return QRectF(0, 0, HEALTHWIDTH, HEALTHHEIGHT);
}

void HealthBarItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    // Draw the groove at the bottom of the blood bar
    // painter->setBrush(QColor(100,0,0));
    // painter->setPen(Qt::NoPen);
    // painter->drawRoundedRect(0, 0, HEALTHWIDTH, HEALTHHEIGHT,3,3);

    // Display current health level
    painter->setBrush(QColor(255, 0, 0));
    painter->drawRoundedRect(0, 0, HEALTHWIDTH * m_ratio, HEALTHHEIGHT,3,3);

    // Draw a black border on the outer layer
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(Qt::black, 1));
    painter->drawRoundedRect(0, 0, HEALTHWIDTH, HEALTHHEIGHT,3,3);
}