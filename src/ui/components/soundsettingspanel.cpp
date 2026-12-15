#include "soundsettingspanel.h"
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QCheckBox>
#include <QLabel>
#include <QLayout>
#include "soundmanager.h"


SoundSettingsPanel::SoundSettingsPanel(QWidget *parent)
    : QWidget{parent}
{
    initContentPanel();
    hide();
}

void SoundSettingsPanel::showPanel()
{
    if(parentWidget())
    {
        setGeometry(parentWidget()->rect());
    }

    moveContentPanelToCenter();
    show();
    raise();
}

void SoundSettingsPanel::initContentPanel()
{
    m_contentPanel = new QWidget(this);
    m_contentPanel->setFixedSize(CONTENT_WIDTH, CONTENT_HEIGHT);
    m_contentPanel->setStyleSheet(
        "QWidget {"
        "background-color: #f3dbb1;"
        "border:6px, solid #5c3a21;"
        "border-radius:12px;}"

        "QLabel {"
        "color: #3e2723;"
        "font-family: 'KaiTi', 'Microsoft YaHei';"
        "font-size: 20px;"
        "font-weight: bold;"
        "border:none;}"

        "QCheckBox {"
        "color: #3e2723;"
        "font-family: 'KaiTi', 'Microsoft YaHei';"
        "font-size: 18px;"
        "font-weight: bold;"
        "border:none;}"
        );

    initControls(m_contentPanel);
    initCloseButton(m_contentPanel);
}

void SoundSettingsPanel::moveContentPanelToCenter()
{
    if(!m_contentPanel) return;
    m_contentPanel->move((width() - CONTENT_WIDTH)/2, (height() - CONTENT_HEIGHT)/2);
}

void SoundSettingsPanel::initControls(QWidget* contentPanel)
{
    QVBoxLayout* layout = new QVBoxLayout(contentPanel);
    layout->setContentsMargins(30, 50, 30, 30);
    layout->setSpacing(20);

    QLabel* title = new QLabel(QStringLiteral("-设置声音-"), contentPanel);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 26px;"
        "color: #a84300;"
        );
    layout->addWidget(title);

    m_muteCheckBox = new QCheckBox(QStringLiteral("静音"), contentPanel);
    layout->addWidget(m_muteCheckBox);
    connect(m_muteCheckBox, &QCheckBox::toggled, this, &SoundSettingsPanel::onMuteToggled);

    QString sliderStyle =
        "QSlider { border: none; }"
        "QSlider::groove:horizontal { border: 2px solid #5c3a21; height: 12px; background: #3e2723;"
                          " border-radius: 6px; margin: 0 8px; }"
        "QSlider::handle:horizontal { background: #d4af37; border: 2px solid #5c3a21; width: 24px;"
                          " margin: -6px 0; border-radius: 12px; }"
        "QSlider::handle:horizontal:hover { background: #f3c945; }";

    layout->addWidget(new QLabel(QStringLiteral("背景音乐"), contentPanel));
    m_bgmVolumeSlider = new QSlider(Qt::Horizontal, contentPanel);
    m_bgmVolumeSlider->setRange(0, 100);
    m_bgmVolumeSlider->setValue(static_cast<int>(m_lastBgmVolume * 100.0));
    m_bgmVolumeSlider->setStyleSheet(sliderStyle);
    connect(m_bgmVolumeSlider, &QSlider::valueChanged, this, [](int value){
        SoundManager::getInstance().setBgmVolume(value/100.0);
    });
    layout->addWidget(m_bgmVolumeSlider);

    layout->addWidget(new QLabel(QStringLiteral("游戏音效"), contentPanel));
    m_sfxVolumeSlider = new QSlider(Qt::Horizontal, contentPanel);
    m_sfxVolumeSlider->setRange(0, 100);
    m_sfxVolumeSlider->setValue(static_cast<int>(m_lastSfxVolume * 100.0));
    m_sfxVolumeSlider->setStyleSheet(sliderStyle);
    connect(m_sfxVolumeSlider, &QSlider::valueChanged, this, [](int value){
        SoundManager::getInstance().setSfxVolume(value/100.0);
    });
    layout->addWidget(m_sfxVolumeSlider);

    layout->addStretch();
}

void SoundSettingsPanel::initCloseButton(QWidget* contentPanel)
{
    m_closeButton = new QPushButton(contentPanel);
    m_closeButton->setFixedSize(CLOSE_BUTTON_SIZE, CLOSE_BUTTON_SIZE);
    m_closeButton->setCursor(Qt::PointingHandCursor);
    m_closeButton->setStyleSheet(
        "QPushButton {background-color: #d32f2f; color: white; border-radius: 20px; "
        "font-size: 24px; font-weight: bold; border: none;}"
        "QPushButton:hover{ background-color: #f44336;}"
        );
    m_closeButton->setText(QStringLiteral("X"));
    m_closeButton->move(CONTENT_WIDTH - CLOSE_BUTTON_SIZE - 3, -8);

    connect(m_closeButton, &QPushButton::clicked, this, [this](){
        hide();
        emit closed();
    });
}

void SoundSettingsPanel::onMuteToggled(bool checked)
{
    if(checked)
    {
        m_lastBgmVolume = m_bgmVolumeSlider->value()/100.0;
        m_lastSfxVolume = m_sfxVolumeSlider->value()/100.0;

        m_bgmVolumeSlider->setValue(0.0);
        m_sfxVolumeSlider->setValue(0.0);
        m_bgmVolumeSlider->setEnabled(false);
        m_sfxVolumeSlider->setEnabled(false);
    }else{
        m_bgmVolumeSlider->setEnabled(true);
        m_sfxVolumeSlider->setEnabled(true);

        m_bgmVolumeSlider->setValue(static_cast<int>(m_lastBgmVolume * 100.0));
        m_sfxVolumeSlider->setValue(static_cast<int>(m_lastSfxVolume * 100.0));
    }
}

void SoundSettingsPanel::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, 160));
}

void SoundSettingsPanel::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    moveContentPanelToCenter();
}