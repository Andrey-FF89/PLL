// Лабораторная работа 6. Вариант 5.
// Распознавание лиц на изображении с dlib (frontal_face_detector) в фоновом потоке.
//
// Архитектура:
//  * GUI-поток: QLabel с изображением, кнопки «Открыть» и «Найти лица»,
//    QProgressBar (неопределённый режим) и QListWidget со списком прямоугольников.
//  * Фоновый поток (собственный класс FaceDetectorThread : public QThread):
//    выполняет тяжёлую операцию dlib::get_frontal_face_detector()(image).
//    В конструктор потока передаётся КОПИЯ QImage — общего буфера нет,
//    поэтому гонки данных не возникает; на всякий случай доступ к состоянию
//    защищён QMutex (демонстрация требования лабы).
//  * По завершении поток испускает сигнал facesFound(QList<dlib::rectangle>-подобный
//    список), GUI рисует рамки поверх изображения.
//
// Почему нельзя обновлять QLabel напрямую из фонового потока:
//  виджеты Qt не потокобезопасны; работа с GUI разрешена только в том потоке,
//  в котором создан QApplication (GUI-поток). Из фона — только через сигналы
//  (queued connection) или QMetaObject::invokeMethod.
//
// Альтернатива без QThread — QtConcurrent::run + QFutureWatcher
// (см. main.cpp, флаг USE_QTCONCURRENT).
//
// Сборка CMake: см. CMakeLists.txt (dlib подключается через find_package(dlib)
// либо add_subdirectory(path/to/dlib)).

#include "facedetectorthread.h"

#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QImage>
#include <QtConcurrentRun>
#include <QFutureWatcher>

#ifdef HAS_DLIB
#include <dlib/image_processing.h>
#include <dlib/image_io.h>
#endif

// ---------------------------------------------------------------------
//  Окно приложения
// ---------------------------------------------------------------------
class FaceWindow : public QMainWindow
{
    Q_OBJECT
public:
    FaceWindow()
    {
        imageLabel_ = new QLabel("Изображение не загружено");
        imageLabel_->setAlignment(Qt::AlignCenter);
        imageLabel_->setMinimumSize(480, 360);

        openBtn_   = new QPushButton("Открыть");
        detectBtn_ = new QPushButton("Найти лица");
        detectBtn_->setEnabled(false);

        progress_ = new QProgressBar;
        progress_->setRange(0, 0);          // НЕОПРЕДЕЛЁННЫЙ режим (busy indicator)
        progress_->setTextVisible(false);
        progress_->setVisible(false);

        list_ = new QListWidget;
        list_->setMaximumHeight(140);

        auto* buttons = new QHBoxLayout;
        buttons->addWidget(openBtn_);
        buttons->addWidget(detectBtn_);
        buttons->addWidget(progress_);
        buttons->addStretch();

        auto* central = new QWidget;
        auto* lay = new QVBoxLayout(central);
        lay->addLayout(buttons);
        lay->addWidget(imageLabel_, 1);
        lay->addWidget(list_);
        setCentralWidget(central);

        connect(openBtn_,   &QPushButton::clicked, this, &FaceWindow::openFile);
        connect(detectBtn_, &QPushButton::clicked, this, &FaceWindow::startDetection);
    }

private slots:
    void openFile()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, "Открыть изображение", QString(),
            "Images (*.png *.jpg *.jpeg *.bmp)");
        if (path.isEmpty()) return;

        QImage img(path);
        if (img.isNull()) {
            QMessageBox::warning(this, "Ошибка", "Не удалось загрузить изображение.");
            return;
        }
        original_ = img.convertToFormat(QImage::Format_RGB888);
        currentShown_ = original_;
        imageLabel_->setPixmap(QPixmap::fromImage(currentShown_));
        detectBtn_->setEnabled(true);
        list_->clear();
    }

    void startDetection()
    {
        if (original_.isNull()) return;

        progress_->setVisible(true);
        detectBtn_->setEnabled(false);
        list_->clear();

        // Передаём фоновому потоку КОПИЮ изображения (original_ копируется
        // по значению) — общий буфер отсутствует.
        //
        // Переключатель реализации: по умолчанию собственный QThread;
        // при LAB6_QTCONCURRENT=1 используется QtConcurrent::run + QFutureWatcher.
        const bool useConcurrent =
            qEnvironmentVariableIntValue("LAB6_QTCONCURRENT") > 0;

        if (!useConcurrent) {
            // ---------- способ 1: собственный класс-поток (QThread) ----------
            thread_ = new FaceDetectorThread(original_, this);

            // Сигнал из фонового потока -> слот GUI-потока (QueuedConnection
            // выбирается автоматически, т.к. объекты живут в разных потоках).
            connect(thread_, &FaceDetectorThread::facesFound,
                    this, &FaceWindow::onFacesFound);
            connect(thread_, &FaceDetectorThread::finished,
                    thread_, &QObject::deleteLater);
            thread_->start();
        } else {
            // ---------- способ 2: QtConcurrent + QFutureWatcher ----------
            // Тяжёлая операция уходит в пул потоков QThreadPool, а QFutureWatcher
            // ловит finished() в GUI-потоке. Роль watcher — мост между рабочим
            // потоком пула и GUI: только он может безопасно трогать виджеты.
            auto* watcher = new QFutureWatcher<QList<RectInfo>>(this);
            connect(watcher, &QFutureWatcher<QList<RectInfo>>::finished, this,
                    [this, watcher] {
                        onFacesFound(watcher->result());
                        watcher->deleteLater();
                    });
            watcher->setFuture(QtConcurrent::run(detectFaces, original_));
        }
    }

    void onFacesFound(const QList<RectInfo>& faces)
    {
        progress_->setVisible(false);
        detectBtn_->setEnabled(true);

        // Рисуем рамки поверх копии исходного изображения (в GUI-потоке!)
        currentShown_ = original_;
        QPainter p(&currentShown_);
        p.setPen(QPen(Qt::red, 3));
        for (const RectInfo& r : faces) {
            p.drawRect(r.x, r.y, r.w, r.h);
            list_->addItem(QString("Лицо: x=%1 y=%2 w=%3 h=%4")
                           .arg(r.x).arg(r.y).arg(r.w).arg(r.h));
        }
        p.end();
        imageLabel_->setPixmap(QPixmap::fromImage(currentShown_));

        if (faces.isEmpty())
            list_->addItem("Лица не найдены");
    }

private:
    QLabel*       imageLabel_;
    QPushButton*  openBtn_;
    QPushButton*  detectBtn_;
    QProgressBar* progress_;
    QListWidget*  list_;

    QImage original_;      // исходное изображение (RGB888)
    QImage currentShown_;  // изображение с нарисованными рамками
    FaceDetectorThread* thread_ = nullptr;
};

#include "main.moc"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    FaceWindow w;
    w.setWindowTitle("Lab 6: Face detection (dlib) in background thread");
    w.resize(900, 700);
    w.show();
    return app.exec();
}
