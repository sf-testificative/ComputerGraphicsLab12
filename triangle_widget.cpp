#include "triangle_widget.h"

#include <QOpenGLContext>
#include <QImage>
#include <QDebug>

TriangleWidget::TriangleWidget(QWidget *parent): QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    animationTimer_.setInterval(16);
    connect(&animationTimer_, &QTimer::timeout, this, &TriangleWidget::animationStep);
}

TriangleWidget::~TriangleWidget()
{
    animationTimer_.stop();

    if (context())
    {
        makeCurrent();
        renderer_.release();
        doneCurrent();
    }
}

void TriangleWidget::initializeGL()
{
    if (!renderer_.initialize())
        qWarning() << "Не удалось инициализировать OpenGL.";
}

void TriangleWidget::resizeGL(int width, int height)
{
    const qreal ratio = devicePixelRatioF();

    renderer_.resize(qRound(width * ratio), qRound(height * ratio));
}

void TriangleWidget::paintGL()
{
    renderer_.draw();
}

void TriangleWidget::keyPressEvent(QKeyEvent *event)
{
    if (renderer_.keyPress(event->key())) {
        update();
        event->accept();
        return;
    }

    QOpenGLWidget::keyPressEvent(event);
}

void TriangleWidget::setSelectedFigure(int figure)
{
    renderer_.setSelectedFigure(figure);
    setFocus();
    update();
}

void TriangleWidget::rotateSelected(float degrees)
{
    renderer_.rotateSelected(degrees);
    setFocus();
    update();
}

void TriangleWidget::setAutoRotation(bool enabled)
{
    renderer_.setAutoRotation(enabled);

    if (enabled)
        animationTimer_.start();
    else
        animationTimer_.stop();

    setFocus();
}

void TriangleWidget::animationStep()
{
    renderer_.updateAnimation();
    update();
}

bool TriangleWidget::loadTexture(int slot, const QString &fileName)
{
    qDebug() << "loadTexture: start, slot =" << slot;

    if (slot < 0 || slot > 2) {
        qWarning() << "Некорректный номер текстуры:" << slot;
        return false;
    }

    QImage image(fileName);

    if (image.isNull()) {
        qWarning() << "Не удалось загрузить изображение:" << fileName;
        return false;
    }

    image = image.convertToFormat(QImage::Format_RGBA8888).mirrored(false, true);

    if (!isValid() || !context())
    {
        qWarning() << "OpenGL-контекст не инициализирован";
        return false;
    }

    makeCurrent();

    if (QOpenGLContext::currentContext() != context())
    {
        qWarning() << "Не удалось активировать OpenGL-контекст";
        doneCurrent();
        return false;
    }

    qDebug() << "Передача изображения рендереру:" << image.size();

    const bool result = renderer_.loadTexture(slot, image);

    qDebug() << "Загрузка завершена";

    doneCurrent();

    qDebug() << "doneCurrent завершён";

    update();

    qDebug() << "update вызван";

    setFocus();

    qDebug() << "setFocus завершён";

    return result;
}