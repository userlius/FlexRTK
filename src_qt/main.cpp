/*****************************************************************
* @file:      main.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "mainwindow.h"
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QLibraryInfo>
#include <QTranslator>
#include <QSplashScreen>
#include <QPixmap>
#include <QThread>
#include <QIcon>


void setApplicationStyle(QApplication &app)
{
    
    app.setStyle("Fusion");
    
    
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    
    QApplication::setOrganizationName("Flex");
    QApplication::setOrganizationDomain("Flex.com");
    QApplication::setApplicationName("Flex RTK");
    QApplication::setApplicationVersion("1.0.0");
    
    
    QApplication::setWindowIcon(QIcon(":/icons/flexrtk.ico"));
    
    
    setApplicationStyle(app);
    
    
    QString appDir = QCoreApplication::applicationDirPath();
    QCoreApplication::addLibraryPath(appDir);
    QCoreApplication::addLibraryPath(appDir + "/dll");
    
    
    MainWindow mainWindow;
    mainWindow.show();
    
    return app.exec();
} 
