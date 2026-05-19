#include "mainwindow.h"

#include <QApplication>
#include <QTimer>

#include "TApplication.h"
#include "TSystem.h"

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // must be called before creating QApplication, from Qt 5.13, not needed for Qt6
    QtWebEngine::initialize();
#endif

    argc = 1;                              // hide all additional parameters from ROOT and Qt
    TApplication tApp("uno", &argc, argv); // ROOT application

    char *argv2[3];
    argv2[0] = argv[0];
    argv2[1] = 0;

    QApplication myApp(argc, argv2); // Qt application

    // let run ROOT event loop
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, []() { gSystem->ProcessEvents(); });
    timer.setSingleShot(false);
    timer.start(4);

    // top window
    MainWindow *mainWindow = new MainWindow();
    mainWindow->setMinimumWidth(600);
    mainWindow->setMinimumHeight(400);

    mainWindow->setWindowTitle(QString("Data processing program for Windows"));

    QObject::connect(&myApp, &QApplication::lastWindowClosed, &myApp, &QApplication::quit);

    QString style = R"(
    QWidget {
        font-family: 'CodeNewRoman Nerd Font Mono';
        font-size: 12pt;
        font-weight: bold
    }

    QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox {
        color: #3F51B5;
    }

    QScrollBar:vertical {
        background: #e0e0e0;
        width: 8px;
        margin: 0px;
        border-radius: 4px;
    }

    QScrollBar::handle:vertical {
        background: #888;
        min-height: 20px;
        border-radius: 4px;
    }

    QScrollBar::handle:vertical:hover {
        background: #555;
    }

    QToolTip {
        background-color: #333333;
        color: white;
        border: none;
        padding: 4px;
        border-radius: 4px;
    }
    )";
    qApp->setStyleSheet(style);

    mainWindow->show();

    return myApp.exec();

    // QApplication a(argc, argv);
    // MainWindow w;
    // w.show();
    // return a.exec();
}
