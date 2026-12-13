#ifndef TRIANGLE_WIDGET_H
#define TRIANGLE_WIDGET_H

#include <QOpenGLWidget>
#include <QKeyEvent>
#include <QTimer>

#include "triangle_renderer.h"

class TriangleWidget : public QOpenGLWidget
{
    Q_OBJECT

public:
    explicit TriangleWidget(QWidget *parent = nullptr);
    ~TriangleWidget() override;

    void setSelectedFigure(int figure);
    bool loadTexture(int slot, const QString &fileName);

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    TriangleRenderer renderer_;
};

#endif