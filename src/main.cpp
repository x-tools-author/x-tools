/***************************************************************************************************
 * Copyright 2018-2026 x-tools-author(x-tools@outlook.com). All rights reserved.
 *
 * The file is encoded using "utf8 with bom", it is a part of xTools project.
 *
 * xTools is licensed according to the terms in the file LICENCE(GPL V3) in the root of the source
 * code directory.
 **************************************************************************************************/
#include <QDebug>
#include <QScreen>

#if 0 // X_ENABLE_SINGLE_APPLICATION
#include <singleapplication.h>
#endif

#if X_ENABLE_LOG
#include "x/log/log.h"
#endif

#include "application.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
#if X_ENABLE_LOG
    // Remember the previous handler so that it can be restored before shutdown.
    QtMessageHandler previousMessageHandler = qInstallMessageHandler(xLog::Log::messageHandler);
#endif

    Application::setOrganizationName("xTools");
    Application::setApplicationName("xTools");
    Application::setupHdpi();
    Application app(argc, argv);
    app.setCustomSplashScreen(QPixmap(":/res/images/splash_screen.svg"));

#if 0 // X_ENABLE_SINGLE_APPLICATION
    SingleApplication sApp(argc, argv);
    if (sApp.isSecondary()) {
        return 0;
    }
#endif

    app.setupLanguage();
    app.showSplashScreenMessage(QObject::tr("Application is booting..."));
    app.setupAppStyle();
    app.setupColorScheme();

    MainWindow window;
    QSplashScreen *splash = app.splashScreen();
    if (splash) {
        splash->finish(&window);
    }

    const QSize size(1366, 768);
    window.resize(size);
    window.show();
    window.moveToCenter();
    window.load();

#if 0 // X_ENABLE_SINGLE_APPLICATION
    QObject::connect(&sApp, &SingleApplication::instanceStarted, &window, [&window]() {
        window.show();
        window.raise();
        window.activateWindow();
        QApplication::beep();
    });
#endif

    const int ret = Application::exec();

#if X_ENABLE_LOG
    // Restore the default handler as soon as the event loop has stopped. Qt (in particular the
    // macOS cocoa platform plugin) still emits warnings while the widgets and the application
    // object are being destroyed. Letting them reach xLog::Log::messageHandler() would touch
    // objects that are already gone, which aborts the process on quit.
    qInstallMessageHandler(previousMessageHandler);
#endif

    return ret;
}
