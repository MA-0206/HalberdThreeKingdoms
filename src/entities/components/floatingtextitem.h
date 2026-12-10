#ifndef FLOATINGTEXTITEM_H
#define FLOATINGTEXTITEM_H

#include <QGraphicsItem>
#include <QFont>
#include <QPixmap>

class FloatingTextItem : public QGraphicsItem
{
public:
    explicit FloatingTextItem(QGraphicsItem* parent = nullptr);

    void start(const QString& text, qreal startX, qreal startY, QColor color);
    void updateAnimation(qreal dt);
    bool isActive() const {return m_active;}

    QRectF  boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    const int OUTLINE_WIDTH = 5;
    const int OUTLINE_MARGIN = OUTLINE_WIDTH/2 + 2;
    const qreal LIFT_DISTANCE = 30.0;
    const qreal ANIMATION_DURATION = 1.0;
    const qreal INITIAL_Y_OFFSET = 170.0;

    QPixmap m_renderedPixmap;
    QRectF m_bounds;
    qreal m_elapsedTime = 0.0;
    qreal m_startY = 0.0;
    bool m_active;

    void buildRenderedPixmap(const QString& text, QColor color);
    // void init(const QString& text, qreal startX, qreal StartY, QColor color);
    // void playAnimation();
};

#endif // FLOATINGTEXTITEM_H
