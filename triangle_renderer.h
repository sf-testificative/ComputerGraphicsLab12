#ifndef TRIANGLE_RENDERER_H
#define TRIANGLE_RENDERER_H

#include <QOpenGLFunctions_3_3_Core>
#include <QImage>
#include <QByteArray>

class TriangleRenderer : protected QOpenGLFunctions_3_3_Core
{
public:
    bool initialize();
    void resize(int width, int height);
    void draw();
    bool keyPress(int key);
    void release();

    void setSelectedFigure(int figure);
    void rotateSelected(float degrees);
    void setAutoRotation(bool enabled);
    void updateAnimation();

    // slot: 0 — текстура задания 2,
    //       1 — первая текстура задания 3,
    //       2 — вторая текстура задания 3.
    bool loadTexture(int slot, const QImage &image);

private:
    GLuint compileShader(GLenum type, const char *source);
    GLuint createProgram(const char *vs, const char *fs);

    bool createGeometry();
    bool createTextures();

    void setMvp(GLuint program, const float *mvp);

    void drawTetrahedron();
    void drawTexturedCube();
    void drawBlendedCube();
    void drawCircle();

    GLuint uploadTexture(const QImage &image);

private:
    bool functionsReady_ = false;
    bool initialized_ = false;
    bool autoRotation_ = false;

    int width_ = 1;
    int height_ = 1;

    int selectedFigure_ = 0;

    // 0 — тетраэдр, 1 — куб с текстурой,
    // 2 — куб с двумя текстурами, 3 — круг.
    float angles_[4] = {0.0f, 0.0f, 0.0f, 0.0f};

    float tetraX_ = 0.0f;
    float tetraY_ = 0.0f;
    float tetraZ_ = 0.0f;

    float colorFactor_ = 0.5f;
    float blendFactor_ = 0.5f;

    float circleScaleX_ = 0.55f;
    float circleScaleY_ = 0.55f;

    GLuint tetraProgram_ = 0;
    GLuint textureProgram_ = 0;
    GLuint blendProgram_ = 0;
    GLuint circleProgram_ = 0;

    GLuint tetraVao_ = 0;
    GLuint tetraVbo_ = 0;

    GLuint cubeVao_ = 0;
    GLuint cubeVbo_ = 0;

    GLuint circleVao_ = 0;
    GLuint circleVbo_ = 0;

    GLuint textures_[3] = {0, 0, 0};
};

#endif