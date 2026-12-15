#ifndef SOUNDSETTINGSPANEL_H
#define SOUNDSETTINGSPANEL_H

#include <QWidget>

class QCheckBox;
class QSlider;
class QPushButton;

class SoundSettingsPanel : public QWidget {
    Q_OBJECT
public:
    explicit SoundSettingsPanel(QWidget *parent = nullptr);
    void showPanel();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void initContentPanel();
    void initControls(QWidget* contentPanel);
    void initCloseButton(QWidget* contentPanel);
    void moveContentPanelToCenter();
    void onMuteToggled(bool checked);

    QWidget* m_contentPanel = nullptr;
    QCheckBox* m_muteCheckBox = nullptr;
    QSlider* m_bgmVolumeSlider = nullptr;
    QSlider* m_sfxVolumeSlider = nullptr;
    QPushButton* m_closeButton = nullptr;

    qreal m_lastBgmVolume = 0.0;
    qreal m_lastSfxVolume = 0.0;

    const int CONTENT_WIDTH = 420;
    const int CONTENT_HEIGHT = 320;
    const int CLOSE_BUTTON_SIZE = 40;
signals:
    void closed();
};

#endif // SOUNDSETTINGSPANEL_H
