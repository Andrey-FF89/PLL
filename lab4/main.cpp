#include "photoframe.h"

#include <QApplication>
#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QTransform>
#include <QResizeEvent>
#include <QFileInfo>
#include <QVBoxLayout>
#include <QWidget>
#include <cmath>

// =====================================================================
//  PhotoFrame — центральная область с QLabel и панелью кнопок.
//  Форма собрана кодом (без Designer), как разрешено условием лабы.
// =====================================================================

PhotoFrame::PhotoFrame(QWidget* parent)
    : QWidget(parent)
{
    // --- виджет-картинка по центру ---
    imageLabel_ = new QLabel(this);
    imageLabel_->setAlignment(Qt::AlignCenter);
    imageLabel_->setText("Изображение не загружено");
    imageLabel_->setMinimumSize(320, 240);
    imageLabel_->setBackgroundRole(QPalette::Dark);
    imageLabel_->setAutoFillBackground(true);

    // --- кнопки панели инструментов ---
    openBtn_    = new QPushButton(QStringLiteral("Открыть"), this);
    zoomInBtn_  = new QPushButton(QStringLiteral("+"), this);
    zoomOutBtn_ = new QPushButton(QStringLiteral("\u2212"), this); // −
    fitBtn_     = new QPushButton(QStringLiteral("По размеру окна"), this);
    rotateBtn_  = new QPushButton(QStringLiteral("Повернуть"), this);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(openBtn_);
    buttons->addWidget(zoomInBtn_);
    buttons->addWidget(zoomOutBtn_);
    buttons->addWidget(fitBtn_);
    buttons->addWidget(rotateBtn_);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(buttons);
    layout->addWidget(imageLabel_, /*stretch=*/1);

    // --- минимум три связи сигнал/слот: clicked кнопок ---
    connect(openBtn_,    &QPushButton::clicked, this, &PhotoFrame::openImage);
    connect(zoomInBtn_,  &QPushButton::clicked, this, &PhotoFrame::zoomIn);
    connect(zoomOutBtn_, &QPushButton::clicked, this, &PhotoFrame::zoomOut);
    connect(fitBtn_,     &QPushButton::clicked, this, &PhotoFrame::fitToWindow);
    connect(rotateBtn_,  &QPushButton::clicked, this, &PhotoFrame::rotate);
}

// ---------------------------------------------------------------------
// Открытие файла. Если файл не читается как изображение — QMessageBox::warning.
// ---------------------------------------------------------------------
void PhotoFrame::openImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Открыть изображение"),
        QString(),
        QStringLiteral("Images (*.png *.jpg *.bmp);;All files (*)"));

    if (path.isEmpty())
        return; // пользователь нажал «Отмена»

    QPixmap pm;
    if (!pm.load(path)) {                      // не картинка / битый файл
        QMessageBox::warning(
            this,
            QStringLiteral("Ошибка"),
            QStringLiteral("Файл не является изображением или повреждён:\n%1")
                .arg(path));
        return;
    }

    sourcePixmap_ = pm;
    fileName_     = path;
    scale_        = 1.0;
    rotation_     = 0;
    fitMode_      = false;

    updateImage();
    updateStatus();
}

// ---------------------------------------------------------------------
// Пересборка итогового изображения:
//   QPixmap::transformed(QTransform().rotate(rotation_)) + scaled(..., KeepAspectRatio)
// ---------------------------------------------------------------------
void PhotoFrame::updateImage()
{
    if (sourcePixmap_.isNull())
        return;

    // 1) поворот вокруг центра исходного pixmap
    QTransform tr;
    tr.rotate(rotation_);
    QPixmap rotated = sourcePixmap_.transformed(tr, Qt::SmoothTransformation);

    // 2) масштабирование
    QPixmap shown;
    if (fitMode_) {
        // вписать в доступную область метки с сохранением пропорций
        shown = rotated.scaled(imageLabel_->size(),
                               Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
    } else {
        const int w = std::max(1, static_cast<int>(std::lround(rotated.width()  * scale_)));
        const int h = std::max(1, static_cast<int>(std::lround(rotated.height() * scale_)));
        shown = rotated.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    imageLabel_->setPixmap(shown);
    updateStatus();
}

// ---------------------------------------------------------------------
// Масштаб ±10 %, границы [10 %, 400 %].
// ---------------------------------------------------------------------
void PhotoFrame::zoomIn()
{
    if (sourcePixmap_.isNull()) return;
    fitMode_ = false;                       // ручное масштабирование отключает fit
    scale_ = qMin(kMaxScale, scale_ + kStep);
    updateImage();
}

void PhotoFrame::zoomOut()
{
    if (sourcePixmap_.isNull()) return;
    fitMode_ = false;
    scale_ = qMax(kMinScale, scale_ - kStep);
    updateImage();
}

// ---------------------------------------------------------------------
// «По размеру окна»: вычисляем scale так, чтобы картинка вписалась в QLabel.
// ---------------------------------------------------------------------
void PhotoFrame::fitToWindow()
{
    if (sourcePixmap_.isNull()) return;
    fitMode_ = true;

    // Повёрнутые размеры
    const QSize sz = (rotation_ == 90 || rotation_ == 270)
                         ? QSize(sourcePixmap_.height(), sourcePixmap_.width())
                         : sourcePixmap_.size();

    const QSize avail = imageLabel_->size();
    if (sz.isEmpty() || avail.isEmpty()) return;

    const double sx = double(avail.width())  / sz.width();
    const double sy = double(avail.height()) / sz.height();
    scale_ = std::clamp(sx < sy ? sx : sy, kMinScale, kMaxScale);

    updateImage();
}

// ---------------------------------------------------------------------
// Поворот на 90° по часовой стрелке.
// ---------------------------------------------------------------------
void PhotoFrame::rotate()
{
    if (sourcePixmap_.isNull()) return;
    rotation_ = (rotation_ + 90) % 360;
    updateImage();
}

// ---------------------------------------------------------------------
// resizeEvent — третий обязательный «источник» сигнала/слота:
// при изменении размера окна в режиме fit перерисовываем картинку.
// ---------------------------------------------------------------------
void PhotoFrame::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (fitMode_ && !sourcePixmap_.isNull())
        updateImage();
}

// ---------------------------------------------------------------------
// Статус-бар: имя файла, разрешение, масштаб в процентах.
// ---------------------------------------------------------------------
void PhotoFrame::updateStatus()
{
    QMainWindow* win = findChild<QMainWindow*>();
    if (!win) {
        // на случай, если виджет вложен глубже
        for (QWidget* w = parentWidget(); w; w = w->parentWidget())
            if ((win = qobject_cast<QMainWindow*>(w))) break;
    }
    if (!win) return;

    if (sourcePixmap_.isNull()) {
        win->statusBar()->showMessage(QStringLiteral("Готов"));
        return;
    }

    const QString name = QFileInfo(fileName_).fileName();
    const QString text = QStringLiteral("%1  |  %2\u00d7%3 px  |  \u041c\u0430\u0441\u0448\u0442\u0430\u0431: %4 %  |  \u041f\u043e\u0432\u043e\u0440\u043e\u0442: %5\u00b0")
        .arg(name)
        .arg(sourcePixmap_.width())
        .arg(sourcePixmap_.height())
        .arg(qRound(scale_ * 100.0))
        .arg(rotation_);

    win->statusBar()->showMessage(text);
}

// =====================================================================
//  main: собираем QMainWindow, центральная область — PhotoFrame.
// =====================================================================
int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("\u0424\u043e\u0442\u043e\u0440\u0430\u043c\u043a\u0430")); // Фоторамка
    window.resize(900, 650);

    auto* frame = new PhotoFrame(&window);
    window.setCentralWidget(frame);
    window.statusBar()->showMessage(QStringLiteral("Готов"));

    window.show();
    return app.exec();
}
