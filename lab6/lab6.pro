# Лабораторная работа 6. Вариант 5. Сборка qmake (Qt Widgets + dlib).
#
# Как подключается dlib при сборке qmake (для отчёта):
#  1) Системный пакет Debian/Ubuntu:  sudo apt install libdlib-dev
#     заголовки: /usr/include/dlib   -> INCLUDEPATH += /usr/include
#     библиотека: /usr/lib/x86_64-linux-gnu/libdlib.so -> LIBS += -ldlib
#  2) dlib из исходников: после сборки (cmake --build . --target install)
#     в DLIB_ROOT=/opt/dlib укажите:
#       qmake DLIB_ROOT=/opt/dlib
#     либо раскомментируйте строки ниже вручную.
#
# Сборка:
#   qmake6 lab6.pro        # или qmake, если в PATH стоит Qt5/Qt6 qmake
#   make -j$(nproc)
# Без dlib (заглушка детекции):
#   qmake6 lab6.pro USE_DLIB=0 && make

QT      += core gui widgets concurrent

CONFIG  += c++17

TEMPLATE = app
TARGET    = lab6

HEADERS  += facedetectorthread.h
SOURCES  += main.cpp \
            facedetectorthread.cpp

# main.cpp содержит Q_OBJECT-класс, поэтому нужен moc для .cpp:
DISTFILES +=

# Подключаем dlib, только если реально найдены заголовки и библиотека.
# Переопределение из командной строки: qmake6 lab6.pro USE_DLIB=0
USE_DLIB = 1

dlib_hdr = /usr/include/dlib/image_processing/frontal_face_detector.h
exists($$dlib_hdr): HAS_DLIB_HDR = 1

equals(HAS_DLIB_HDR, 1) {
    DEFINES += HAS_DLIB

    !isEmpty(DLIB_ROOT) {
        INCLUDEPATH += $$DLIB_ROOT/include
        LIBS        += -L$$DLIB_ROOT/lib -ldlib
    } else {
        # системная установка (apt install libdlib-dev)
        INCLUDEPATH += /usr/include
        LIBS        += -ldlib
    }

    # dlib использует X11 и потоки
    LIBS += -lpthread
}
