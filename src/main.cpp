#include "mainwindow.h"
#include "splash.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <QIcon>
#include <QStringList>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("MetCode");
    QApplication::setOrganizationDomain("metcode.local");
    QApplication::setApplicationName("MetCode Air");
    QApplication::setApplicationVersion("3.1.0");
    QApplication::setWindowIcon(QIcon(":/assets/app-logo.png"));
    QApplication::setStyle("Fusion");

    QFont uiFont("Segoe UI", 9);
    QApplication::setFont(uiFont);

    auto *window = new MainWindow;
    window->setAttribute(Qt::WA_DeleteOnClose, true);
    const QStringList arguments = QCoreApplication::arguments();
    const QString initialProject =
        arguments.size() > 1 && !arguments.at(1).startsWith("--")
            ? arguments.at(1) : QString();
    const bool autoRun = arguments.contains("--run");
    const bool showDocs = arguments.contains("--docs");
    const int themePos = arguments.indexOf("--theme");
    const QString themeId = themePos >= 0 && themePos + 1 < arguments.size()
                                ? arguments.at(themePos + 1) : QString();

    auto *splash = new Splash;
    splash->setAttribute(Qt::WA_DeleteOnClose, true);
    QObject::connect(splash, &Splash::finished, window,
                     [window, splash, initialProject, autoRun, showDocs, themeId] {
        window->show();
        window->raise();
        window->activateWindow();
        splash->close();
        if (!themeId.isEmpty()) {
            window->setThemeById(themeId);
        }
        if (!initialProject.isEmpty()) {
            window->openPath(initialProject);
            if (autoRun) {
                QTimer::singleShot(350, window,
                                   [window] { window->runCurrentProject(); });
            }
        }
        if (showDocs) {
            QTimer::singleShot(450, window,
                               [window] { window->showDocumentation(); });
        }
    });
    splash->show();
    splash->raise();
    splash->activateWindow();

    return app.exec();
}
