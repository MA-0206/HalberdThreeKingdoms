#ifndef SKILLBARWIDGET_H
#define SKILLBARWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <vector>
#include <QString>

class Player;
class QMouseEvent;
class QEvent;
class QPainter;

class SkillBarWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SkillBarWidget(Player* player, QWidget *parent = nullptr);

    void refresh();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void initSlots();

    void paintSlot(QPainter& painter, int slotIndex);
    void paintCooldownOverlay(QPainter& painter, int slotIndex, const QRect& iconRect);
    void paintNoMpOverlay(QPainter& painter, int slotIndex, const QRect& iconRect);
    void paintKeyLabel(QPainter& painter, int slotIndex, const QRect& iconRect);

    int getSlotAtPosition(const QPoint& pos) const;
    QString buildSkillToolTip(int slotIndex) const;

    Player* m_player = nullptr;
    std::vector<QString> m_skillIds;
    std::vector<QPixmap> m_skillIcons;

    const int SLOT_SIZE = 60;
    const int SLOT_SPACING = 10;
    const int SLOT_MARGIN = 20;
    const int KEY_LABEL_HEIGHT = 18;

    const std::vector<QString> KEY_LABLES = {
        QStringLiteral("Y"), QStringLiteral("U"), QStringLiteral("I"),
        QStringLiteral("O"), QStringLiteral("L")
    };

signals:
};

#endif // SKILLBARWIDGET_H
