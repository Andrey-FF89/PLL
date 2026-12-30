#include "facedetectorthread.h"

#include <QList>
#include <QMutexLocker>

#ifdef HAS_DLIB
#include <dlib/image_processing/frontal_face_detector.h>
#include <dlib/image_processing.h>
#include <dlib/opencv.h>          // cv_image адаптер (необязателен)
#include <vector>
#endif

// ---------------------------------------------------------------------
//  Собственно детекция. Вынесена в свободную функцию, чтобы её же можно
//  было вызвать из QtConcurrent::run (альтернативная реализация).
// ---------------------------------------------------------------------
QList<RectInfo> detectFaces(const QImage& img)
{
    QList<RectInfo> result;

#ifdef HAS_DLIB
    // dlib работает со своим форматом изображений. Конвертируем QImage -> dlib.
    QImage rgb = img.convertToFormat(QImage::Format_RGB888);
    const int width  = rgb.width();
    const int height = rgb.height();

    // array2d<pixel_rgb8>: копируем построчно (bytesPerLine QImage может быть
    // выровнен, поэтому прямой указатель на данные использовать нельзя).
    dlib::array2d<dlib::pixel_rgb8> image;
    image.set_size(width, height);
    for (int y = 0; y < height; ++y) {
        const uchar* src = rgb.constScanLine(y);
        auto row = image[y];   // строка dlib::array2d
        for (int x = 0; x < width; ++x) {
            row[x].red   = src[3 * x + 0];
            row[x].green = src[3 * x + 1];
            row[x].blue  = src[3 * x + 2];
        }
    }

    // Тяжёлая операция: детектор Хинге (встроенный, вес уже внутри dlib).
    static dlib::frontal_face_detector detector = dlib::get_frontal_face_detector();
    std::vector<dlib::rectangle> faces = detector(image);

    for (const dlib::rectangle& r : faces)
        result.append(RectInfo{ int(r.left()), int(r.top()),
                                int(r.width()), int(r.height()) });
#else
    // Сборка без dlib: заглушка, чтобы приложение оставалось запускаемым.
    // В отчёте укажите, как подключить dlib (см. CMakeLists.txt / lab6.pro).
    Q_UNUSED(img);
#endif

    return result;
}

// ---------------------------------------------------------------------
//  FaceDetectorThread
// ---------------------------------------------------------------------
FaceDetectorThread::FaceDetectorThread(const QImage& imageCopy, QObject* parent)
    : QThread(parent), image_(imageCopy.copy())   // ЯВНАЯ копия — не общий буфер
{
}

void FaceDetectorThread::run()
{
    // Работаем только со своей копией image_ — GUI-поток тем временем отзывчив.
    QList<RectInfo> faces = detectFaces(image_);

    {
        QMutexLocker lock(&mutex_);   // демонстрация защиты состояния потока
        if (cancelled_) return;       // если поток остановили — сигнал не шлём
    }

    // Испускаем сигнал; соединение queued -> слот выполнится в GUI-потоке.
    emit facesFound(faces);
}
