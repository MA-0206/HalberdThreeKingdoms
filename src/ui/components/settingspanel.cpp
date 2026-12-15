#include "settingspanel.h"
#include <QPainter>
#include <QLayout>
#include <QPushButton>

SettingsPanel::SettingsPanel(QWidget *parent)
    : QWidget{parent}
{
    initContentPanel();
    hide();
}

void SettingsPanel::showPanel()
{
    if(parentWidget())
    {
        setGeometry(parentWidget()->rect());
    }
    moveContentPanelToCenter();
    show();
    raise();
    emit opened();
}

void SettingsPanel::initContentPanel()
{
    m_contentPanel = new QWidget(this);
    m_contentPanel->setFixedSize(CONTENT_WIDTH, CONTENT_HEIGHT);
    m_contentPanel->setStyleSheet(
        "QWidget {background-color: #f3dbb1; border: 6px solid #5c3a21; border-radius:12px; }"
        );
    initButtons(m_contentPanel);
    initCloseButtons(m_contentPanel);

    m_soundSettingsPanel = new SoundSettingsPanel(this);
    m_soundSettingsPanel->setGeometry(rect());
}

void SettingsPanel::moveContentPanelToCenter()
{
    if(!m_contentPanel) return;
    m_contentPanel->move((width() - CONTENT_WIDTH)/2, (height() - CONTENT_HEIGHT)/2);
}

void SettingsPanel::initButtons(QWidget* contentPanel)
{
    QVBoxLayout* layout = new QVBoxLayout(contentPanel);
    layout->setContentsMargins(30, 40, 30, 30);
    layout->setSpacing(20);

    QString btnStyle =
        "QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fde08d, stop:1 #d4af37);"
                       "color: #3e2723; border: 3px solid #5c3a21; border-radius: 8px;"
                       "font-family: 'KaiTi', 'Microsoft YaHei'; font-size: 22px;"
                       "font-weight: bold; padding: 8px; }"
        "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
                       "stop:0 #fff0b3, stop:1 #f3c945); }"
        "QPushButton:pressed { background: #d4af37; }";

    QPushButton* continueButton = new QPushButton(QStringLiteral("继续游戏"), contentPanel);
    continueButton->setStyleSheet(btnStyle);
    connect(continueButton, &QPushButton::clicked, this, [this](){
        hide();
        emit closed();
    });
    layout->addWidget(continueButton);

    QPushButton* soundButton = new QPushButton(QStringLiteral("设置声音"), contentPanel);
    soundButton->setStyleSheet(btnStyle);
    connect(soundButton, &QPushButton::clicked, this, [this](){
        m_soundSettingsPanel->showPanel();
    });
    layout->addWidget(soundButton);

    QPushButton* exitButton = new QPushButton(QStringLiteral("返回地图"), contentPanel);
    exitButton->setStyleSheet(btnStyle);
    connect(exitButton, &QPushButton::clicked, this, [this](){
        hide();
        emit closed();
        emit returnToMapRequested();
    });
    layout->addWidget(exitButton);
}

void SettingsPanel::initCloseButtons(QWidget* contentPanel)
{
    m_closeButton = new QPushButton(contentPanel);
    m_closeButton->setFixedSize(CLOSE_BUTTON_SIZE, CLOSE_BUTTON_SIZE);
    m_closeButton->setCursor(Qt::PointingHandCursor);
    m_closeButton->setStyleSheet(
        "QPushButton { background-color: #d32f2f; color: white; border-radius: 20px;"
        "font-size: 24px; font-weight: bold; border: none; }"
        "QPushButton:hover { background-color: #f44336; }"
        );

    m_closeButton->setText(QStringLiteral("X"));
    m_closeButton->move(CONTENT_WIDTH - CLOSE_BUTTON_SIZE -3, -8);
    connect(m_closeButton, &QPushButton::clicked, this, [this](){
        hide();
        emit closed();
    });
}

void SettingsPanel::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, 140));
}

void SettingsPanel::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    moveContentPanelToCenter();
    if(m_soundSettingsPanel)
    {
        m_soundSettingsPanel->setGeometry(rect());
    }
}