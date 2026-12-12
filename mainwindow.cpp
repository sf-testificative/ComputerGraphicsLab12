#include "mainwindow.h"
#include "triangle_widget.h"

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QFileDialog>
#include <QKeyEvent>
#include <QFrame>
#include <QCoreApplication>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent)
{
    setWindowTitle("Лабораторная работа OpenGL");
    resize(1280, 820);
    setMinimumSize(900, 650);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    QWidget *panel = new QWidget(central);
    panel->setFixedWidth(245);

    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(8, 8, 8, 8);
    panelLayout->setSpacing(9);

    auto *figureBox = new QGroupBox("Выбрать фигуру");
    auto *figureLayout = new QVBoxLayout(figureBox);

    figureGroup_ = new QButtonGroup(this);

    const QStringList figureNames = {
        "Тетраэдр",
        "Куб с текстурой",
        "Куб с двумя текстурами",
        "Цветовой круг HSV"
    };

    for (int i = 0; i < figureNames.size(); ++i) {
        auto *radio = new QRadioButton(figureNames[i]);
        figureGroup_->addButton(radio, i);
        figureLayout->addWidget(radio);

        if (i == 0)
            radio->setChecked(true);
    }

    connect(figureGroup_, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int id) { glWidget_->setSelectedFigure(id); });

    panelLayout->addWidget(figureBox);

    auto *rotationBox = new QGroupBox("Вращение");
    auto *rotationLayout = new QVBoxLayout(rotationBox);

    auto *leftButton = new QPushButton("Повернуть влево");
    auto *rightButton = new QPushButton("Повернуть вправо");

    rotationLayout->addWidget(leftButton);
    rotationLayout->addWidget(rightButton);


    connect(leftButton, &QPushButton::clicked, this, [this]() {
        glWidget_->rotateSelected(-10.0f);
    });

    connect(rightButton, &QPushButton::clicked, this, [this]() {
        glWidget_->rotateSelected(10.0f);
    });

    panelLayout->addWidget(rotationBox);

    auto *textureBox = new QGroupBox("Загрузка изображений");
    auto *textureLayout = new QVBoxLayout(textureBox);

    const QStringList textureNames = {
        "Задание 2",
        "Текстура 1 Задания 3",
        "Текстура 2 Задания 3"
    };

    for (int i = 0; i < 3; ++i) {
        auto *button = new QPushButton(textureNames[i]);
        textureLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, i]() {
            chooseTexture(i);
        });
    }

    panelLayout->addWidget(textureBox);

    auto *helpBox = new QGroupBox("Комбинации");
    auto *helpLayout = new QVBoxLayout(helpBox);

    auto *help = new QLabel(
        "Тетраэдр:\n"
        "W / S: вверх / вниз\n"
        "A / D: влево / вправо\n"
        "Q / E: ближе / дальше\n\n"
        "Куб с текстурой:\n"
        "1 / 2: влияние цвета\n\n"
        "Куб с двумя текстурами:\n"
        "3 / 4: смешивание текстур\n\n"
        "Градиентный круг:\n"
        "Стрелки: масштаб по X и Y\n\n"
        "R: сброс параметров"
        );

    help->setWordWrap(true);
    helpLayout->addWidget(help);
    panelLayout->addWidget(helpBox);

    panelLayout->addStretch();

    glWidget_ = new TriangleWidget(central);
    glWidget_->setMinimumSize(600, 500);

    mainLayout->addWidget(panel);
    mainLayout->addWidget(glWidget_, 1);

    glWidget_->setFocus();
}

void MainWindow::chooseTexture(int slot)
{
    qDebug() << "chooseTexture: START";

    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Выберите изображение",
        QString(),
        "Images (*.png *.jpg *.jpeg *.bmp)"
        );

    qDebug() << "Selected file:" << fileName;

    if (fileName.isEmpty()) {
        qDebug() << "File selection cancelled";
        return;
    }

    qDebug() << "Before loadTexture";

    bool result = glWidget_->loadTexture(slot, fileName);

    qDebug() << "After loadTexture:" << result;

    if (result) {
        qDebug() << "Before updateTextureLabel";

        updateTextureLabel(slot, fileName);

        qDebug() << "After updateTextureLabel";
    }

    qDebug() << "chooseTexture: END";
}

void MainWindow::updateTextureLabel(int slot, const QString &fileName)
{
    if (slot < 0 || slot >= 3)
        return;

    if (!textureLabels_[slot]) {
        qWarning() << "textureLabels_[" << slot << "] is nullptr!";
        return;
    }

    textureLabels_[slot]->setText(fileName);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    QCoreApplication::sendEvent(glWidget_, event);
}