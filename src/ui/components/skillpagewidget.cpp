#include "skillpagewidget.h"
#include "player.h"
#include "gameprogress.h"
#include "jsonparser.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

SkillPageWidget::SkillPageWidget(Player* player, QWidget *parent)
    : QWidget{parent}, m_player(player)
{
    initLayout();
    hide();
}

void SkillPageWidget::showPage()
{
    refreshContent();
    show();
    raise();
}

void SkillPageWidget::hidePage()
{
    hide();
    emit closed();
}

void SkillPageWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor(243, 219, 177));
    painter.fillRect(0, 0, width(), HEADER_HEIGHT, QColor(92, 58, 33));
    painter.fillRect(0, HEADER_HEIGHT - 4, width(), 4, QColor(212, 175, 55));
    painter.fillRect(0, height() - FOOTER_HEIGHT, width(), FOOTER_HEIGHT, QColor(92, 58, 33));
    painter.fillRect(0, height() - FOOTER_HEIGHT, width(), 4, QColor(212, 175, 55));
}

void SkillPageWidget::initLayout()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    QWidget* headerWidght = new QWidget(this);
    headerWidght->setFixedHeight(HEADER_HEIGHT);
    headerWidght->setStyleSheet("background:transparent;");
    initHeaderBar(headerWidght);
    mainLayout->addWidget(headerWidght);

    QWidget* cardsContainter = new QWidget(this);
    cardsContainter->setStyleSheet("background:transparent;");
    initCardsArea(cardsContainter);
    mainLayout->addWidget(cardsContainter, 1);

    QWidget* footerWidget = new QWidget(this);
    footerWidget->setFixedHeight(FOOTER_HEIGHT);
    footerWidget->setStyleSheet("background:transparent;");
    initFooterBar(footerWidget);
    mainLayout->addWidget(footerWidget);
}

void SkillPageWidget::initHeaderBar(QWidget* headerWidget)
{
    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(30, 10, 20, 10);
    headerLayout->setSpacing(10);

    QLabel* titleLabel = new QLabel(QStringLiteral("技 能"), headerWidget);
    titleLabel->setStyleSheet(
        "color: #fde08d; font-size: 32px; font-weight: bold; "
        "font-family: 'KaiTi', 'Microsoft YaHei'; background: transparent; border: none;");
    headerLayout->addWidget(titleLabel);

    headerLayout->addStretch();

    QPushButton* closeButton = new QPushButton(QStringLiteral("X"), headerWidget);
    closeButton->setFixedSize(40, 40);
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setStyleSheet(
        "QPushButton { background-color: #d32f2f; color: white; border-radius: 20px; "
        "font-size: 22px; font-weight: bold; border: none; }"
        "QPushButton:hover { background-color: #f44336; }");

    connect(closeButton, &QPushButton::clicked, this, &SkillPageWidget::hidePage);
    headerLayout->addWidget(closeButton);
}

void SkillPageWidget::initFooterBar(QWidget* footerWidget)
{
    QHBoxLayout* footerLayout = new QHBoxLayout(footerWidget);
    footerLayout->setContentsMargins(30, 10, 30, 10);
    footerLayout->setSpacing(60);

    footerLayout->addStretch();

    m_meritLabel = new QLabel(footerWidget);
    m_meritLabel->setStyleSheet(
        "color: #fde08d; font-size: 20px; font-weight: bold; "
        "font-family: 'KaiTi', 'Microsoft YaHei'; background: transparent; border: none;");
    m_meritLabel->setAlignment(Qt::AlignCenter);
    footerLayout->addWidget(m_meritLabel);

    m_skillPointLabel = new QLabel(footerWidget);
    m_skillPointLabel->setStyleSheet(
        "color: #fde08d; font-size: 20px; font-weight: bold; "
        "font-family: 'KaiTi', 'Microsoft YaHei'; background: transparent; border: none;");
    m_skillPointLabel->setAlignment(Qt::AlignCenter);
    footerLayout->addWidget(m_skillPointLabel);

    footerLayout->addStretch();
}

void SkillPageWidget::initCardsArea(QWidget* cardsContainer)
{
    if(m_player == nullptr) return;

    const auto& skillSlots = m_player->getConfig().SkillSlots;
    if(skillSlots.empty()) return;

    QHBoxLayout* cardsLayout = new QHBoxLayout(cardsContainer);
    cardsLayout->setAlignment(Qt::AlignCenter);
    cardsLayout->setSpacing(30);

    for(int slotIndex = 0; slotIndex < static_cast<int>(skillSlots.size()); ++slotIndex)
    {
        CardUI card;

        QWidget* cardWidget = new QWidget(cardsContainer);
        cardWidget->setFixedSize(CARD_WIDTH, CARD_HEIGHT);
        cardWidget->setObjectName(QStringLiteral("skillCard"));
        cardWidget->setStyleSheet(
            "QWidget#skillCard { "
            "background-color: #ede0c8; border: 3px solid #5c3a21; border-radius: 10px; }");
        QVBoxLayout* cardLayout = new QVBoxLayout(cardWidget);
        cardLayout->setContentsMargins(12, 12, 12, 12);
        cardLayout->setSpacing(8);

        card.iconLabel = new QLabel(cardWidget);
        card.iconLabel->setAlignment(Qt::AlignCenter);
        card.iconLabel->setFixedHeight(ICON_DISPLAY_SIZE + 10);
        card.iconLabel->setStyleSheet("border: none; background: transparent;");
        cardLayout->addWidget(card.iconLabel);

        card.nameLabel = new QLabel(cardWidget);
        card.nameLabel->setAlignment(Qt::AlignCenter);
        card.nameLabel->setStyleSheet(
            "font-size: 18px; font-weight: bold; color: #3e2723; "
            "font-family: 'KaiTi', 'Microsoft YaHei'; border: none; background: transparent;");
        cardLayout->addWidget(card.nameLabel);

        card.descriptionLabel = new QLabel(cardWidget);
        card.descriptionLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        card.descriptionLabel->setWordWrap(true);
        card.descriptionLabel->setFixedHeight(60);
        card.descriptionLabel->setStyleSheet(
            "font-size: 13px; color: #5c3a21; "
            "font-family: 'KaiTi', 'Microsoft YaHei'; border: none; background: transparent;");
        cardLayout->addWidget(card.descriptionLabel);

        card.infoLabel = new QLabel(cardWidget);
        card.infoLabel->setAlignment(Qt::AlignCenter);
        card.infoLabel->setStyleSheet(
            "font-size: 14px; color: #3e2723; "
            "font-family: 'KaiTi', 'Microsoft YaHei'; border: none; background: transparent;");
        cardLayout->addWidget(card.infoLabel);

        card.costLabel = new QLabel(cardWidget);
        card.costLabel->setAlignment(Qt::AlignCenter);
        card.costLabel->setStyleSheet(
            "font-size: 13px; color: #a84300; font-weight: bold; "
            "font-family: 'KaiTi', 'Microsoft YaHei'; border: none; background: transparent;");
        cardLayout->addWidget(card.costLabel);

        card.actionButton = new QPushButton(cardWidget);
        card.actionButton->setCursor(Qt::PointingHandCursor);
        card.actionButton->setStyleSheet(
            "QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 #fde08d, stop:1 #d4af37); color: #3e2723; border: 2px solid #5c3a21; "
            "border-radius: 6px; font-family: 'KaiTi', 'Microsoft YaHei'; "
            "font-size: 16px; font-weight: bold; padding: 8px; }"
            "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 #fff0b3, stop:1 #f3c945); }"
            "QPushButton:disabled { background-color: #a8a8a8; color: #666; }");
        connect(card.actionButton, &QPushButton::clicked, this, [this, slotIndex](){
            onActionButtonClicked(slotIndex);
        });
        cardLayout->addWidget(card.actionButton);

        cardsLayout->addWidget(cardWidget);
        m_cards.push_back(card);
    }
}

void SkillPageWidget::refreshContent()
{
    m_meritLabel->setText(QStringLiteral("军功：%1").arg(GameProgress::getInstance().getMerit()));
    m_skillPointLabel->setText(QStringLiteral("技能点：%1").arg(GameProgress::getInstance().getSkillPoint()));
    for(int i = 0; i < static_cast<int>(m_cards.size()); ++i)
    {
        refreshCard(i);
    }
}

void SkillPageWidget::refreshCard(int slotIndex)
{
    if(slotIndex < 0 || slotIndex >= static_cast<int>(m_cards.size())) return;
    if(m_player == nullptr) return;

    const auto& skillSlots = m_player->getConfig().SkillSlots;
    if(slotIndex >= skillSlots.size()) return;

    QString skillId = skillSlots[slotIndex];
    SkillConfig skillConfig = JsonParser::getInstance().getSkillConfig(skillId);
    int level = GameProgress::getInstance().getSkillLevel(skillId);

    CardUI& card = m_cards[slotIndex];
    Skill* skill = m_player->getSkill(skillId);

    const QString iconPath = (level < 1) ? (":/assets/images/ui/skills/icons/" + skillId + "_gray") :
                                 (":/assets/images/ui/skills/icons/" + skillId);
    QPixmap icon(iconPath);
    if(!icon.isNull())
    {
        card.iconLabel->setPixmap(icon.scaled(ICON_DISPLAY_SIZE, ICON_DISPLAY_SIZE,
                                    Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }else{
        card.iconLabel->setPixmap(QPixmap());
    }

    if(level < 1)
    {
        card.nameLabel->setText(QString("%1(未学习)").arg(skillConfig.name));
    }else{
        card.nameLabel->setText(QString("%1 Lv.%2").arg(skillConfig.name).arg(level));
    }

    card.descriptionLabel->setText(skillConfig.description);
    card.infoLabel->setText
        (QString("蓝耗:%1, 冷却:%2秒").arg(skill->getSkillCurrentMpCost()).arg(skillConfig.coolDown, 0, 'f', 1));

    int skillPointCost = (slotIndex == 0) ? 1 : 2;
    int meritCost = skillConfig.learnMeritCost;
    bool canAfford = (GameProgress::getInstance().getMerit() >= meritCost)
                     && (GameProgress::getInstance().getSkillPoint() >= skillPointCost);

    if(level >= GameProgress::MAX_SKILL_LEVEL)
    {
        card.costLabel->setText("已满级");
        card.actionButton->setText("已满级");
        card.actionButton->setEnabled(false);
    }else if(level < 1)
    {
        card.costLabel->setText(QString("学习需%1技能点+%2军功").arg(skillPointCost).arg(meritCost));
        card.actionButton->setText("学 习");
        card.actionButton->setEnabled(canAfford);
    }else{
        card.costLabel->setText(QString("升级需%1技能点+%2军功").arg(skillPointCost).arg(meritCost));
        card.actionButton->setText("升 级");
        card.actionButton->setEnabled(canAfford);
    }
}

void SkillPageWidget::onActionButtonClicked(int slotIndex)
{
    if(slotIndex < 0 || slotIndex >= static_cast<int>(m_cards.size())) return;
    if(m_player == nullptr) return;

    const auto& skillSlot = m_player->getConfig().SkillSlots;
    if(slotIndex >= static_cast<int>(skillSlot.size())) return;

    QString skillId = skillSlot[slotIndex];
    int currentLevel = GameProgress::getInstance().getSkillLevel(skillId);
    SkillConfig skillconfig = JsonParser::getInstance().getSkillConfig(skillId);

    int merit = skillconfig.learnMeritCost;
    int pointCost = (slotIndex == 0) ? 1 : 2;
    bool success = GameProgress::getInstance().tryUpgradeSkill(skillId, merit, pointCost);

    if(success)
    {
        qDebug() << "SkillPageWidget: upgrade SUCCESS | skillId:" << skillId
                 << "| newLevel:" << GameProgress::getInstance().getSkillLevel(skillId)
                 << "| remaining merit:" << GameProgress::getInstance().getMerit()
                 << "| remaining skillPoints:" << GameProgress::getInstance().getSkillPoint();
        refreshContent();
    }else{
        qDebug()<<"SkillPageWidget::onActionButtonClicked:the skill upgrade failed: " << skillId;
    }
}