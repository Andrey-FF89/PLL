#pragma once

#include <QThread>
#include <QImage>
#include <QList>
#include <QMutex>

// Простая сериализуемая структура-прямоугольник лица.
// (dlib::rectangle не регистрируется в мета-типах; мы переносим данные
//  в RectInfo и испускаем сигнал со списком QList<RectInfo>.)
struct RectInfo {
    int x = 0, y = 0, w = 0, h = 0;   // левый-верхний угол + размеры
};
Q_DECLARE_METATYPE(RectInfo)
Q_DECLARE_METATYPE(QList<RectInfo>)

// Собственно детекция лиц (dlib::frontal_face_detector). Вынесена в свободную
// функцию, чтобы её можно было вызвать и из QThread::run(), и из
// QtConcurrent::run(). Принимает изображение по const-ссылке, внутри работает
// только со своей копией данных — общего буфера с GUI нет.
QList<RectInfo> detectFaces(const QImage& img);

// ---------------------------------------------------------------------
//  Фоновый поток детекции лиц dlib::frontal_face_detector.
//  В конструктор передаётся КОПИЯ QImage — фоновый поток работает только
//  со своей копией, поэтому GUI может продолжать использовать original_.
//  QMutex защищён доступ к внутреннему состоянию потока (демонстрация
//  синхронизации из условия лабы).
// ---------------------------------------------------------------------
class FaceDetectorThread : public QThread
{
    Q_OBJECT
public:
    explicit FaceDetectorThread(const QImage& imageCopy, QObject* parent = nullptr);

signals:
    // Список найденных прямоугольников (аналог std::vector<dlib::rectangle>)
    void facesFound(const QList<RectInfo>& faces);

protected:
    void run() override;   // выполняется в ФОНОВОМ потоке

private:
    QImage image_;         // копия изображения — общего буфера с GUI нет
    QMutex mutex_;         // защита доступа к состоянию потока
    bool   cancelled_ = false;
};
