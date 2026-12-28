TEMPLATE = app
TARGET = mugi_tests
CONFIG += testcase
QT += testlib
include(../src/src.pri)
DEFINES += FIXTURES_DIR=\\\"$$ROOT_DIR/tools/fixtures/out\\\" BUNDLE_DIR=\\\"$$ROOT_DIR/tools/bundle/out\\\"
SOURCES += mugi_tests.cpp t_core.cpp t_matroska.cpp t_popup.cpp t_dictionary.cpp t_session.cpp t_app.cpp t_harness.cpp
HEADERS += fakeplayer.h
