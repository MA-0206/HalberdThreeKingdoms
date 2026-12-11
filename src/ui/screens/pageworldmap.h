#ifndef PAGEWORLDMAP_H
#define PAGEWORLDMAP_H

#include <QWidget>
#include <QPushButton>
#include "pageselectrole.h"

namespace Ui {
class PageWorldMap;
}

class PageWorldMap : public QWidget
{
    Q_OBJECT

public:
    explicit PageWorldMap(QWidget *parent = nullptr);
    ~PageWorldMap();

    void setSelectedRole(const QString& role){m_currentRole = role;}

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    Ui::PageWorldMap *ui;

    QString m_currentRole;
    QPushButton* m_returnToTown = nullptr;
    const int CORNER_BUTTON_MARGIN = 20;
    const int CORNER_BUTTON_SIZE = 110;

    void selectLevel();
    void returnMainMenu();
    void initReturnToTown();
    void positionCornerButton(QPushButton* button);

signals:
    void requestEnterLevel(const QString& roleName, const QString& levelId);
    void requestReturnToMenu();
    void requestReturnToTown();
};

#endif // PAGEWORLDMAP_H
