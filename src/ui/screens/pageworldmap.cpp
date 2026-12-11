#include "pageworldmap.h"
#include "ui_pageworldmap.h"

PageWorldMap::PageWorldMap(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PageWorldMap)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_StyledBackground, true);
    selectLevel();
    returnMainMenu();
    initReturnToTown();
}

PageWorldMap::~PageWorldMap()
{
    delete ui;
}

void PageWorldMap::selectLevel()
{
    connect(ui->btn_level1, &QPushButton::clicked, this, [=](){
        emit requestEnterLevel(m_currentRole,"level_1");
    });
}

void PageWorldMap::initReturnToTown()
{
    m_returnToTown = new QPushButton(this);
    m_returnToTown->setFixedSize(CORNER_BUTTON_SIZE, CORNER_BUTTON_SIZE);
    m_returnToTown->setCursor(QCursor(Qt::PointingHandCursor));
    m_returnToTown->setStyleSheet(
        "QPushButton { border-image:url(:/assets/images/ui/buttons/returnTown);}"
        "QPushButton:hover {border-image:url(:/assets/images/ui/buttons/returnTown_hover)}"
        );

    connect(m_returnToTown, &QPushButton::clicked, this, &PageWorldMap::requestReturnToTown);
    positionCornerButton(m_returnToTown);
    m_returnToTown->raise();
}

void PageWorldMap::positionCornerButton(QPushButton* button)
{
    if(!button) return;

    int buttonX = width() - button->width() - CORNER_BUTTON_MARGIN;
    int buttonY = height() - button->height() - CORNER_BUTTON_MARGIN;
    button->move(buttonX, buttonY);
}

void PageWorldMap::returnMainMenu()
{
    connect(ui->btn_backToMain, &QPushButton::clicked, this, [=](){
        emit requestReturnToMenu();
    });
}

void PageWorldMap::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    positionCornerButton(m_returnToTown);
}
