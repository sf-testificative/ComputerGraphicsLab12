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
    bool functionsReady = false;
    bool initialized = false;
    bool autoRotation = false;

    int width = 1;
    int height = 1;

    int selectedFigure = 0;

    float angles[4] = {0.0f, 0.0f, 0.0f, 0.0f};

    float tetraX = 0.0f;
    float tetraY = 0.0f;
    float tetraZ = 0.0f;

    float colorFactor = 0.5f;
    float blendFactor = 0.5f;

    float circleScaleX = 0.55f;
    float circleScaleY = 0.55f;

    GLuint tetraProgram = 0;
    GLuint textureProgram = 0;
    GLuint blendProgram = 0;
    GLuint circleProgram = 0;

    GLuint tetraVao = 0;
    GLuint tetraVbo = 0;

    GLuint cubeVao = 0;
    GLuint cubeVbo = 0;

    GLuint circleVao = 0;
    GLuint circleVbo = 0;

    GLuint textures[3] = {0, 0, 0};
};

#endif