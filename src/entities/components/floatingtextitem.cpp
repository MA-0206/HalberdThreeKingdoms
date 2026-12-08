#include "floatingtextitem.h"
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

FloatingTextItem::FloatingTextItem(const QString& text, qreal startX, qreal startY,QColor color,
                                   QGraphicsItem* parent)
    :QGraphicsTextItem(text,parent), m_text(text),m_textColor(color)
{
    init(text, startX, startY, color);
}

void FloatingTextItem::init(const QString&text, qreal startX, qreal startY, QColor color)
{
    m_font = QFont("Arial Black", 16, QFont::Bold);
    m_font.setItalic(true);

    QFontMetricsF fm(m_font);
    m_bounds = fm.boundingRect(m_text);

    setPos(startX, startY);
    setZValue(200);

    playAnimation();
}

QRectF FloatingTextItem::boundingRect() const
{
    return m_bounds.adjusted(-6, -6, 6, 6);
}

void FloatingTextItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    painter->setRenderHint(QPainter::Antialiasing);

    QPainterPath path;
    path.addText(0, m_bounds.height(), m_font, m_text);

    QPen pen(Qt::black, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);

    painter->setPen(Qt::NoPen);
    painter->setBrush(m_textColor);
    painter->drawPath(path);
}

void FloatingTextItem::playAnimation()
{
    QParallelAnimationGroup* group = new QParallelAnimationGroup(this);

    // Ascend upwards
    QPropertyAnimation* moveAnim = new QPropertyAnimation(this, "y");
    moveAnim->setDuration(1000);
    moveAnim->setStartValue(y() - 170);
    moveAnim->setEndValue(y() - 200);
    moveAnim->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(moveAnim);

    // Transparency gradually fades away
    QPropertyAnimation* fadeAnim = new QPropertyAnimation(this, "opacity");
    fadeAnim->setDuration(1000);
    fadeAnim->setStartValue(1.0);
    fadeAnim->setEndValue(0.0);
    fadeAnim->setEasingCurve(QEasingCurve::InCubic);
    group->addAnimation(fadeAnim);

    connect(group, &QParallelAnimationGroup::finished, this, &FloatingTextItem::deleteLater);
    group->start();
}