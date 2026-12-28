# Sources shared by the app and the tests (everything except main.cpp).
# hoshidicts is built by bin/build-hoshidicts into build/hoshidicts (ADR-0004).
QT += core gui qml quick quickcontrols2 dbus network concurrent
CONFIG += c++2b link_pkgconfig
PKGCONFIG += mpv

SRC_DIR = $$PWD
ROOT_DIR = $$clean_path($$PWD/..)
HD_SRC = $$ROOT_DIR/third_party/hoshidicts
HD_OUT = $$ROOT_DIR/build/hoshidicts

INCLUDEPATH += $$SRC_DIR $$HD_SRC/include
LIBS += $$HD_OUT/libhoshidicts.a \
        $$HD_OUT/external/zstd/build/cmake/lib/libzstd.a \
        $$HD_OUT/external/libdeflate/libdeflate.a \
        $$HD_OUT/external/utf8proc/libutf8proc.a
PRE_TARGETDEPS += $$HD_OUT/libhoshidicts.a

HEADERS += \
    $$SRC_DIR/cue.h \
    $$SRC_DIR/cueindex.h \
    $$SRC_DIR/textutil.h \
    $$SRC_DIR/subtitles.h \
    $$SRC_DIR/matroska.h \
    $$SRC_DIR/subtiming.h \
    $$SRC_DIR/pinyin.h \
    $$SRC_DIR/glossary.h \
    $$SRC_DIR/popupmodel.h \
    $$SRC_DIR/dictionaries.h \
    $$SRC_DIR/dictfetcher.h \
    $$SRC_DIR/settings.h \
    $$SRC_DIR/library.h \
    $$SRC_DIR/theme.h \
    $$SRC_DIR/translator.h \
    $$SRC_DIR/filepicker.h \
    $$SRC_DIR/portalfilepicker.h \
    $$SRC_DIR/playerbackend.h \
    $$SRC_DIR/mpvplayer.h \
    $$SRC_DIR/mpvvideo.h \
    $$SRC_DIR/session.h \
    $$SRC_DIR/appcontext.h

SOURCES += \
    $$SRC_DIR/cueindex.cpp \
    $$SRC_DIR/textutil.cpp \
    $$SRC_DIR/subtitles.cpp \
    $$SRC_DIR/matroska.cpp \
    $$SRC_DIR/pinyin.cpp \
    $$SRC_DIR/glossary.cpp \
    $$SRC_DIR/popupmodel.cpp \
    $$SRC_DIR/dictionaries.cpp \
    $$SRC_DIR/dictfetcher.cpp \
    $$SRC_DIR/settings.cpp \
    $$SRC_DIR/library.cpp \
    $$SRC_DIR/theme.cpp \
    $$SRC_DIR/translator.cpp \
    $$SRC_DIR/portalfilepicker.cpp \
    $$SRC_DIR/mpvplayer.cpp \
    $$SRC_DIR/mpvvideo.cpp \
    $$SRC_DIR/session.cpp \
    $$SRC_DIR/appcontext.cpp

RESOURCES += $$SRC_DIR/resources.qrc
