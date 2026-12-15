#ifndef SETTINGSPANEL_H
#define SETTINGSPANEL_H

#include <QWidget>
#include "soundsettingspanel.h"

class SettingsPanel : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPanel(QWidget *parent = nullptr);
    void showPanel();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void initContentPanel();
    void initButtons(QWidget* contentPanel);
    void initCloseButtons(QWidget* contentPanel);
    void moveContentPanelToCenter();

    QWidget* m_contentPanel = nullptr;
    SoundSettingsPanel* m_soundSettingsPanel = nullptr;
    QPushButton* m_closeButton = nullptr;

    const int CONTENT_WIDTH = 300;
    const int CONTENT_HEIGHT = 400;
    const int CLOSE_BUTTON_SIZE = 40;

signals:
    void opened();
    void closed();
    void returnToMapRequested();
};

#endif // SETTINGSPANEL_H
