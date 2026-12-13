#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QButtonGroup;
class QRadioButton;
class QCheckBox;
class QLabel;
class QPushButton;
class QKeyEvent;

class TriangleWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void chooseTexture(int slot);
    void updateTextureLabel(int slot, const QString &fileName);

    TriangleWidget *glWidget = nullptr;

    QButtonGroup *figureGroup = nullptr;
    QCheckBox *autoRotation = nullptr;

    QLabel *textureLabels[3] = {nullptr, nullptr, nullptr};
};

#endif