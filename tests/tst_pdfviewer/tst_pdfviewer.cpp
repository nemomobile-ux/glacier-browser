#include <QObject>
#include <QtQuickTest>
#include <QtWebEngineQuick>

class Setup : public QObject {
    Q_OBJECT
public:
    Setup()
    {
        // Must run before QGuiApplication exists.
        QtWebEngineQuick::initialize();
    }
};

QUICK_TEST_MAIN_WITH_SETUP(pdfviewer, Setup)

#include "tst_pdfviewer.moc"
