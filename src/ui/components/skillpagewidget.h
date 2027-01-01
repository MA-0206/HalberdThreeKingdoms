#ifndef SKILLPAGEWIDGET_H
#define SKILLPAGEWIDGET_H

#include <QWidget>
#include <vector>

class Player;
class QLabel;
class QPushButton;

class SkillPageWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SkillPageWidget(Player* player, QWidget *parent = nullptr);

    void showPage();
    void hidePage();
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    void initLayout();
    void initHeaderBar(QWidget* headerWidget);
    void initCardsArea(QWidget* cardsContainer);
    void initFooterBar(QWidget* footerWidget);

    void refreshContent();
    void refreshCard(int slotIndex);
    void onActionButtonClicked(int slotIndex);

    Player* m_player = nullptr;
    QLabel* m_meritLabel = nullptr;
    QLabel* m_skillPointLabel = nullptr;

    struct CardUI{
        QLabel* iconLabel = nullptr;
        QLabel* nameLabel = nullptr;
        QLabel* descriptionLabel = nullptr;
        QLabel* infoLabel = nullptr;
        QLabel* costLabel = nullptr;
        QPushButton* actionButton = nullptr;
    };
    std::vector<CardUI> m_cards;

    const int CARD_WIDTH = 260;
    const int CARD_HEIGHT = 380;
    const int ICON_DISPLAY_SIZE = 110;
    const int HEADER_HEIGHT = 70;
    const int FOOTER_HEIGHT = 60;
signals:
    void closed();
};

#endif // SKILLPAGEWIDGET_H
