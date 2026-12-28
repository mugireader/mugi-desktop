// Runs every test class in one process (Qt needs one QGuiApplication). Names start with the FR they verify.
#include <QGuiApplication>
#include <QQuickWindow>
#include <QSGRendererInterface>

#include "appcontext.h"

int run_core(int, char **);
int run_matroska(int, char **);
int run_dictionary(int, char **);
int run_session(int, char **);
int run_app(int, char **);
int run_harness(int, char **);
int run_popup(int, char **);

int main(int argc, char **argv) {
    qputenv("QT_QPA_PLATFORM", qgetenv("QT_QPA_PLATFORM").isEmpty() ? "offscreen" : qgetenv("QT_QPA_PLATFORM"));
    // Software scene graph: no GPU needed, and libmpv is never started in tests.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    AppContext::registerTypes();
    int rc = 0;
    rc |= run_core(argc, argv);
    rc |= run_matroska(argc, argv);
    rc |= run_popup(argc, argv);
    rc |= run_dictionary(argc, argv);
    rc |= run_session(argc, argv);
    rc |= run_app(argc, argv);
    rc |= run_harness(argc, argv);
    return rc;
}
