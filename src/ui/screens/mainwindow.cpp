#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "soundmanager.h"
#include <qDebug>
#include <QDir>
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->setFixedSize(WINDOW_WIDTH,WINDOW_HEIGHT);

    this->setWindowTitle("执戈三国");
    SoundManager::getInstance().init();
    m_pageManager = new PageManager(ui->stackedWidget,this);
}


MainWindow::~MainWindow()
{
    SoundManager::getInstance().deInit();
    delete ui;
}



