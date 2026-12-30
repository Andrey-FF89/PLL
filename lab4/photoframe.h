#pragma once

#include <QWidget>
#include <QPixmap>
#include <QString>

class QLabel;
class QPushButton;

// Лабораторная работа 4. Вариант 5.
// Просмотрщик изображений «Фоторамка» (Qt Widgets).
//
// Функционал:
//  * QLabel по центру — отображает одну картинку;
//  * «Открыть»  — QFileDialog::getOpenFileName с фильтром *.png *.jpg *.bmp;
//  * «+» / «−»  — масштаб ±10 % в пределах [10 %, 400 %];
//  * «По размеру окна» — вписать картинку в QLabel с сохранением пропорций
//                        (и перерисовка при resizeEvent);
//  * «Повернуть» — поворот на 90° по часовой стрелке (rotation = 0/90/180/270);
//  * статус-бар: имя файла, разрешение, текущий масштаб в %;
//  * если файл не является изображением — QMessageBox::warning.
//
// Реализация: минимум три сигнала/слота (clicked трёх кнопок + resizeEvent),
// итоговое изображение собирается через QPixmap::transformed(QTransform()...)
// и scaled(..., Qt::KeepAspectRatio).
class PhotoFrame : public QWidget
{
    Q_OBJECT

public:
    explicit PhotoFrame(QWidget* parent = nullptr);

protected:
    // Слот-обработчик события изменения размера окна:
    // нужен, чтобы режим «по размеру окна» перерисовывал картинку.
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void openImage();     // кнопка «Открыть»
    void zoomIn();        // кнопка «+»
    void zoomOut();       // кнопка «−»
    void fitToWindow();   // кнопка «По размеру окна»
    void rotate();        // кнопка «Повернуть»

private:
    void updateImage();   // пересборка QPixmap из исходного + scale + rotation
    void updateStatus();  // обновление статус-бара

    QLabel*      imageLabel_ = nullptr;   // центральная метка с картинкой

    QPushButton* openBtn_  = nullptr;
    QPushButton* zoomInBtn_ = nullptr;
    QPushButton* zoomOutBtn_ = nullptr;
    QPushButton* fitBtn_   = nullptr;
    QPushButton* rotateBtn_ = nullptr;

    QPixmap sourcePixmap_;                // исходное (неповёрнутое) изображение
    QString fileName_;                    // полное имя открытого файла

    double scale_   = 1.0;                // текущий масштаб (1.0 == 100 %)
    int    rotation_ = 0;                 // 0 / 90 / 180 / 270 градусов
    bool   fitMode_  = false;             // включён ли режим «по размеру окна»

    static constexpr double kMinScale = 0.10;  // 10 %
    static constexpr double kMaxScale = 4.00;  // 400 %
    static constexpr double kStep     = 0.10;  // шаг 10 %
};
