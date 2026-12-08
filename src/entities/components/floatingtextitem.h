#ifndef FLOATINGTEXTITEM_H
#define FLOATINGTEXTITEM_H

#include <QGraphicsTextItem>
#include <QFont>

class FloatingTextItem : public QGraphicsTextItem
{
    Q_OBJECT
public:
    explicit FloatingTextItem(const QString& text, qreal startX, qreal startY,
                              QColor color, QGraphicsItem* parent = nullptr);
    QRectF  boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QString m_text;
    QFont m_font;
    QColor m_textColor;
    QRectF m_bounds;

    void init(const QString& text, qreal startX, qreal StartY, QColor color);
    void playAnimation();
};

#endif // FLOATINGTEXTITEM_H
