#ifndef HEALTHBARITEM_H
#define HEALTHBARITEM_H

#include <QGraphicsItem>
#include <QPainter>

class HealthBarItem : public QGraphicsItem
{
public:
    HealthBarItem(QGraphicsItem* parent = nullptr);
    void setRatio(qreal ratio);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    qreal m_ratio;
    const int HEALTHWIDTH = 58;
    const int HEALTHHEIGHT = 6;
};

#endif // HEALTHBARITEM_H
