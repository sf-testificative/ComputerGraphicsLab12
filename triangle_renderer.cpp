#include "triangle_renderer.h"

#include <QDebug>
#include <Qt>
#include <vector>
#include <cmath>
#include <cstddef>
#include <algorithm>

namespace {

constexpr float PI = 3.14159265358979323846f;

struct Mat4 {
    float v[16]{};
};

Mat4 identity()
{
    Mat4 m{};
    m.v[0] = m.v[5] = m.v[10] = m.v[15] = 1.0f;
    return m;
}

Mat4 multiply(const Mat4 &a, const Mat4 &b)
{
    Mat4 r{};

    for (int c = 0; c < 4; ++c) {
        for (int row = 0; row < 4; ++row) {
            for (int k = 0; k < 4; ++k) {
                r.v[c * 4 + row] +=
                    a.v[k * 4 + row] * b.v[c * 4 + k];
            }
        }
    }

    return r;
}

Mat4 translate(float x, float y, float z)
{
    Mat4 m = identity();

    m.v[12] = x;
    m.v[13] = y;
    m.v[14] = z;

    return m;
}

Mat4 rotateY(float a)
{
    Mat4 m = identity();

    const float c = std::cos(a);
    const float s = std::sin(a);

    m.v[0] = c;
    m.v[2] = -s;
    m.v[8] = s;
    m.v[10] = c;

    return m;
}

Mat4 rotateX(float a)
{
    Mat4 m = identity();

    const float c = std::cos(a);
    const float s = std::sin(a);

    m.v[5] = c;
    m.v[6] = s;
    m.v[9] = -s;
    m.v[10] = c;

    return m;
}

Mat4 perspective(float fovy, float aspect, float nearPlane, float farPlane)
{
    Mat4 m{};

    const float f = 1.0f / std::tan(fovy * 0.5f);

    m.v[0] = f / aspect;
    m.v[5] = f;
    m.v[10] = (farPlane + nearPlane) /
              (nearPlane - farPlane);
    m.v[11] = -1.0f;
    m.v[14] = (2.0f * farPlane * nearPlane) /
              (nearPlane - farPlane);

    return m;
}

Mat4 makeMvp(float aspect, float x, float y, float z, float rotation)
{
    const Mat4 p = perspective(PI / 3.0f, aspect, 0.1f, 100.0f);
    const Mat4 view = translate(0.0f, 0.0f, -5.0f);

    const Mat4 model = multiply(translate(x, y, z), multiply(rotateY(rotation), rotateX(-0.35f)));

    return multiply(p, multiply(view, model));
}

struct Vertex {
    float x, y, z;
    float r, g, b;
    float u, v;
};

void addFace(std::vector<Vertex> &out, const float *a, const float *b, const float *c, const float *d, const float color[3])
{
    const float uv[6][2] = {
        {0, 0}, {1, 0}, {1, 1},
        {0, 0}, {1, 1}, {0, 1}
    };

    const float *p[6] = {a, b, c, a, c, d};

    for (int i = 0; i < 6; ++i) {
        out.push_back({
            p[i][0], p[i][1], p[i][2],
            color[0], color[1], color[2],
            uv[i][0], uv[i][1]
        });
    }
}

std::vector<Vertex> makeCube()
{
    const float p[8][3] = {
        {-1, -1, -1}, { 1, -1, -1},
        { 1,  1, -1}, {-1,  1, -1},
        {-1, -1,  1}, { 1, -1,  1},
        { 1,  1,  1}, {-1,  1,  1}
    };

    const float c[6][3] = {
        {1, 0.25f, 0.25f},
        {0.25f, 1, 0.25f},
        {0.25f, 0.45f, 1},
        {1, 1, 0.25f},
        {1, 0.25f, 1},
        {0.25f, 1, 1}
    };

    std::vector<Vertex> v;

    addFace(v, p[4], p[5], p[6], p[7], c[0]);
    addFace(v, p[1], p[0], p[3], p[2], c[1]);
    addFace(v, p[0], p[4], p[7], p[3], c[2]);
    addFace(v, p[5], p[1], p[2], p[6], c[3]);
    addFace(v, p[3], p[7], p[6], p[2], c[4]);
    addFace(v, p[0], p[1], p[5], p[4], c[5]);

    return v;
}

QImage makeDefaultImage(bool second)
{
    constexpr int W = 128;
    constexpr int H = 128;

    QImage image(W, H, QImage::Format_RGBA8888);

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int r, g, b;

            if (!second) {
                const bool check = ((x / 16) + (y / 16)) % 2 == 0;

                r = check ? 245 : 35;
                g = check ? 145 : 65;
                b = check ? 35 : 190;
            } else {
                const bool stripe = ((x + y) / 10) % 2 == 0;

                r = stripe ? 25 : 235;
                g = stripe ? 190 : 55;
                b = stripe ? 220 : 65;
            }

            image.setPixelColor(x, y, QColor(r, g, b));
        }
    }

    return image;
}

} // namespace

bool TriangleRenderer::initialize()
{
    if (!initializeOpenGLFunctions())
        return false;

    functionsReady_ = true;

    const char *tetraVS = R"(
#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 vertexColor;

uniform mat4 mvp;

out vec3 color;

void main()
{
    color = vertexColor;
    gl_Position = mvp * vec4(position, 1.0);
}
)";

    const char *tetraFS = R"(
#version 330 core
in vec3 color;
out vec4 fragColor;

void main()
{
    fragColor = vec4(color, 1.0);
}
)";

    const char *cubeVS = R"(
#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 vertexColor;
layout(location=2) in vec2 texCoord;

uniform mat4 mvp;

out vec3 color;
out vec2 uv;

void main()
{
    color = vertexColor;
    uv = texCoord;
    gl_Position = mvp * vec4(position, 1.0);
}
)";

    const char *textureFS = R"(
#version 330 core
in vec3 color;
in vec2 uv;

uniform sampler2D texture1;
uniform float colorFactor;

out vec4 fragColor;

void main()
{
    vec3 texColor = texture(texture1, uv).rgb;
    fragColor = vec4(mix(texColor, texColor * color, colorFactor), 1.0);
}
)";

    const char *blendFS = R"(
#version 330 core
in vec3 color;
in vec2 uv;

uniform sampler2D texture1;
uniform sampler2D texture2;
uniform float blendFactor;

out vec4 fragColor;

void main()
{
    vec3 a = texture(texture1, uv).rgb;
    vec3 b = texture(texture2, uv).rgb;

    fragColor = vec4(mix(a, b, blendFactor), 1.0);
}
)";

    const char *circleVS = R"(
#version 330 core
layout(location=0) in vec2 position;

uniform vec2 scaleXY;
uniform float rotation;

out vec2 p;

void main()
{
    float c = cos(rotation);
    float s = sin(rotation);

    mat2 rot = mat2(c, -s, s, c);
    p = position;

    gl_Position = vec4(rot * (position * scaleXY), 0.0, 1.0);
}
)";

    const char *circleFS = R"(
#version 330 core
in vec2 p;
out vec4 fragColor;

vec3 hsv2rgb(vec3 c)
{
    vec3 rgb = clamp(
        abs(mod(c.x * 6.0 + vec3(0, 4, 2), 6.0) - 3.0) - 1.0,
        0.0,
        1.0
    );

    rgb = rgb * rgb * (3.0 - 2.0 * rgb);

    return c.z * mix(vec3(1.0), rgb, c.y);
}

void main()
{
    float radius = length(p);

    if (radius > 1.0)
        discard;

    float hue = atan(p.y, p.x) / 6.28318530718;

    if (hue < 0.0)
        hue += 1.0;

    float saturation = radius;

    vec3 rgb = hsv2rgb(vec3(hue, saturation, 1.0));

    fragColor = vec4(rgb, 1.0);
}
)";

    tetraProgram_ = createProgram(tetraVS, tetraFS);
    textureProgram_ = createProgram(cubeVS, textureFS);
    blendProgram_ = createProgram(cubeVS, blendFS);
    circleProgram_ = createProgram(circleVS, circleFS);

    if (!tetraProgram_ || !textureProgram_ || !blendProgram_ || !circleProgram_)
    {
        return false;
    }

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glClearColor(0.10f, 0.10f, 0.13f, 1.0f);

    if (!createGeometry() || !createTextures())
        return false;

    initialized_ = true;
    return true;
}

GLuint TriangleRenderer::compileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    if (!ok)
    {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);

        QByteArray log(len, 0);
        glGetShaderInfoLog(shader, len, nullptr, log.data());

        qWarning() << "Shader compilation error:" << log;

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint TriangleRenderer::createProgram(const char *vs, const char *fs)
{
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vs);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fs);

    if (!vertexShader || !fragmentShader)
    {
        if (vertexShader)
            glDeleteShader(vertexShader);

        if (fragmentShader)
            glDeleteShader(fragmentShader);

        return 0;
    }

    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    if (!ok)
    {
        GLint len = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);

        QByteArray log(len, 0);
        glGetProgramInfoLog(program, len, nullptr, log.data());

        qWarning() << "Program link error:" << log;

        glDeleteProgram(program);
        return 0;
    }

    return program;
}

bool TriangleRenderer::createGeometry()
{
    const float s = 0.95f;

    const float top[3] = {0, s, 0};
    const float a[3] = {-s, -s, -s};
    const float b[3] = {s, -s, -s};
    const float c[3] = {0, -s, s};

    const float positions[12][3] = {
        {top[0], top[1], top[2]}, {a[0], a[1], a[2]}, {b[0], b[1], b[2]},
        {top[0], top[1], top[2]}, {b[0], b[1], b[2]}, {c[0], c[1], c[2]},
        {top[0], top[1], top[2]}, {c[0], c[1], c[2]}, {a[0], a[1], a[2]},
        {a[0], a[1], a[2]}, {c[0], c[1], c[2]}, {b[0], b[1], b[2]}
    };

    const float colors[4][3] = {
        {1, 0.15f, 0.15f},
        {0.15f, 1, 0.2f},
        {0.2f, 0.35f, 1},
        {1, 0.8f, 0.1f}
    };

    float tetra[12 * 6];

    for (int i = 0; i < 12; ++i)
    {
        const int face = i / 3;

        for (int k = 0; k < 3; ++k)
            tetra[i * 6 + k] = positions[i][k];

        const float *col = (i % 3 == 0) ? colors[face % 4] : colors[(face + 1) % 4];

        for (int k = 0; k < 3; ++k)
            tetra[i * 6 + 3 + k] = col[k];
    }

    glGenVertexArrays(1, &tetraVao_);
    glGenBuffers(1, &tetraVbo_);

    glBindVertexArray(tetraVao_);
    glBindBuffer(GL_ARRAY_BUFFER, tetraVbo_);

    glBufferData(GL_ARRAY_BUFFER, sizeof(tetra), tetra, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    const std::vector<Vertex> cube = makeCube();

    glGenVertexArrays(1, &cubeVao_);
    glGenBuffers(1, &cubeVbo_);

    glBindVertexArray(cubeVao_);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVbo_);

    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(cube.size() * sizeof(Vertex)), cube.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, r)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    std::vector<float> circle;
    circle.reserve(362 * 2);

    circle.push_back(0.0f);
    circle.push_back(0.0f);

    for (int i = 0; i <= 360; ++i)
    {
        const float angle = float(i) * PI / 180.0f;

        circle.push_back(std::cos(angle));
        circle.push_back(std::sin(angle));
    }

    glGenVertexArrays(1, &circleVao_);
    glGenBuffers(1, &circleVbo_);

    glBindVertexArray(circleVao_);
    glBindBuffer(GL_ARRAY_BUFFER, circleVbo_);

    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(circle.size() * sizeof(float)), circle.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return true;
}

GLuint TriangleRenderer::uploadTexture(const QImage &source)
{
    if (source.isNull() || !functionsReady_)
        return 0;

    const QImage image = source.convertToFormat(QImage::Format_RGBA8888);

    GLuint texture = 0;

    glGenTextures(1, &texture);

    if (texture == 0) {
        qWarning() << "Не удалось создать OpenGL-текстуру";
        return 0;
    }

    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        image.width(),
        image.height(),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image.constBits()
        );

    if (glGetError() != GL_NO_ERROR) {
        qWarning() << "Ошибка glTexImage2D";
        glDeleteTextures(1, &texture);
        return 0;
    }

    glGenerateMipmap(GL_TEXTURE_2D);

    if (glGetError() != GL_NO_ERROR) {
        qWarning() << "Ошибка glGenerateMipmap";
        glDeleteTextures(1, &texture);
        return 0;
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

bool TriangleRenderer::createTextures()
{
    textures_[0] = uploadTexture(makeDefaultImage(false));
    textures_[1] = uploadTexture(makeDefaultImage(false));
    textures_[2] = uploadTexture(makeDefaultImage(true));

    return textures_[0] && textures_[1] && textures_[2];
}

bool TriangleRenderer::loadTexture(int slot, const QImage &image)
{
    if (!functionsReady_ || slot < 0 || slot > 2 || image.isNull())
        return false;

    GLuint newTexture = uploadTexture(image);

    if (!newTexture)
        return false;

    textures_[slot] = newTexture;

    return true;
}

void TriangleRenderer::resize(int width, int height)
{
    width_ = std::max(1, width);
    height_ = std::max(1, height);
}

void TriangleRenderer::setMvp(GLuint program, const float *mvp)
{
    const GLint location = glGetUniformLocation(program, "mvp");

    if (location >= 0)
        glUniformMatrix4fv(location, 1, GL_FALSE, mvp);
}

void TriangleRenderer::drawTetrahedron()
{
    const int left = 0;
    const int bottom = height_ / 2;
    const int w = width_ / 2;
    const int h = height_ - bottom;

    glViewport(left, bottom, w, h);
    glScissor(left, bottom, w, h);

    const float aspect = float(std::max(1, w)) / float(std::max(1, h));

    const Mat4 m = makeMvp(
        aspect,
        tetraX_, tetraY_, tetraZ_,
        angles_[0]
        );

    glUseProgram(tetraProgram_);
    setMvp(tetraProgram_, m.v);

    glBindVertexArray(tetraVao_);
    glDrawArrays(GL_TRIANGLES, 0, 12);
}

void TriangleRenderer::drawTexturedCube()
{
    const int left = width_ / 2;
    const int bottom = height_ / 2;
    const int w = width_ - left;
    const int h = height_ - bottom;

    glViewport(left, bottom, w, h);
    glScissor(left, bottom, w, h);

    const float aspect = float(std::max(1, w)) / float(std::max(1, h));

    const Mat4 m = makeMvp(aspect, 0, 0, 0, angles_[1]);

    glUseProgram(textureProgram_);
    setMvp(textureProgram_, m.v);

    glUniform1f(glGetUniformLocation(textureProgram_, "colorFactor"), colorFactor_);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures_[0]);

    glUniform1i(glGetUniformLocation(textureProgram_, "texture1"), 0);

    glBindVertexArray(cubeVao_);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void TriangleRenderer::drawBlendedCube()
{
    const int left = 0;
    const int bottom = 0;
    const int w = width_ / 2;
    const int h = height_ / 2;

    glViewport(left, bottom, w, h);
    glScissor(left, bottom, w, h);

    const float aspect = float(std::max(1, w)) / float(std::max(1, h));

    const Mat4 m = makeMvp(aspect, 0, 0, 0, angles_[2]);

    glUseProgram(blendProgram_);
    setMvp(blendProgram_, m.v);

    glUniform1f(glGetUniformLocation(blendProgram_, "blendFactor"), blendFactor_);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures_[1]);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, textures_[2]);

    glUniform1i(glGetUniformLocation(blendProgram_, "texture1"), 0);

    glUniform1i(glGetUniformLocation(blendProgram_, "texture2"), 1);

    qDebug() << "cubeVao_ =" << cubeVao_;
    qDebug() << "texture =" << textures_[0];
    qDebug() << "textureProgram_ =" << textureProgram_;
    glBindVertexArray(cubeVao_);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void TriangleRenderer::drawCircle()
{
    const int left = width_ / 2;
    const int bottom = 0;
    const int w = width_ - left;
    const int h = height_ / 2;

    glViewport(left, bottom, w, h);
    glScissor(left, bottom, w, h);

    glDisable(GL_DEPTH_TEST);

    glUseProgram(circleProgram_);

    glUniform2f(
        glGetUniformLocation(circleProgram_, "scaleXY"),
        circleScaleX_,
        circleScaleY_
        );

    glUniform1f(
        glGetUniformLocation(circleProgram_, "rotation"),
        angles_[3]
        );

    glBindVertexArray(circleVao_);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 362);

    glEnable(GL_DEPTH_TEST);
}

void TriangleRenderer::draw()
{
    if (!initialized_)
        return;

    qDebug() << "DRAW START";

    glEnable(GL_SCISSOR_TEST);

    glScissor(0, 0, width_, height_);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    qDebug() << "Before tetrahedron";
    drawTetrahedron();
    qDebug() << "After tetrahedron";

    drawTexturedCube();
    qDebug() << "After textured cube";

    drawBlendedCube();
    qDebug() << "After blended cube";

    drawCircle();
    qDebug() << "After circle";

    glBindVertexArray(0);
    glUseProgram(0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_SCISSOR_TEST);

    qDebug() << "DRAW END";
}

bool TriangleRenderer::keyPress(int key)
{
    constexpr float step = 0.1f;
    constexpr float angleStep = 5.0f * PI / 180.0f;

    switch (key) {
    case Qt::Key_A:
        tetraX_ -= step;
        break;

    case Qt::Key_D:
        tetraX_ += step;
        break;

    case Qt::Key_W:
        tetraY_ += step;
        break;

    case Qt::Key_S:
        tetraY_ -= step;
        break;

    case Qt::Key_Q:
        tetraZ_ -= step;
        break;

    case Qt::Key_E:
        tetraZ_ += step;
        break;

    case Qt::Key_1:
        colorFactor_ = std::max(0.0f, colorFactor_ - 0.05f);
        break;

    case Qt::Key_2:
        colorFactor_ = std::min(1.0f, colorFactor_ + 0.05f);
        break;

    case Qt::Key_3:
        blendFactor_ = std::max(0.0f, blendFactor_ - 0.05f);
        break;

    case Qt::Key_4:
        blendFactor_ = std::min(1.0f, blendFactor_ + 0.05f);
        break;

    case Qt::Key_Left:
        circleScaleX_ = std::max(0.2f, circleScaleX_ - 0.1f);
        break;

    case Qt::Key_Right:
        circleScaleX_ = std::min(2.0f, circleScaleX_ + 0.1f);
        break;

    case Qt::Key_Down:
        circleScaleY_ = std::max(0.2f, circleScaleY_ - 0.1f);
        break;

    case Qt::Key_Up:
        circleScaleY_ = std::min(2.0f, circleScaleY_ + 0.1f);
        break;

    case Qt::Key_R:
        tetraX_ = tetraY_ = tetraZ_ = 0.0f;

        colorFactor_ = 0.5f;
        blendFactor_ = 0.5f;

        circleScaleX_ = 1.0f;
        circleScaleY_ = 1.0f;

        for (float &angle : angles_)
            angle = 0.0f;

        break;

    case Qt::Key_BracketLeft:
        angles_[selectedFigure_] -= angleStep;
        break;

    case Qt::Key_BracketRight:
        angles_[selectedFigure_] += angleStep;
        break;

    default:
        return false;
    }

    return true;
}

void TriangleRenderer::setSelectedFigure(int figure)
{
    if (figure >= 0 && figure <= 3)
        selectedFigure_ = figure;
}

void TriangleRenderer::rotateSelected(float degrees)
{
    if (selectedFigure_ < 0 || selectedFigure_ > 3)
        return;

    angles_[selectedFigure_] += degrees * PI / 180.0f;
}

void TriangleRenderer::setAutoRotation(bool enabled)
{
    autoRotation_ = enabled;
}

void TriangleRenderer::updateAnimation()
{
    if (!autoRotation_)
        return;

    angles_[selectedFigure_] += 0.015f;

    if (angles_[selectedFigure_] > 2.0f * PI)
        angles_[selectedFigure_] -= 2.0f * PI;
}

void TriangleRenderer::release()
{
    if (!functionsReady_)
        return;

    for (GLuint &texture : textures_) {
        if (texture) {
            glDeleteTextures(1, &texture);
            texture = 0;
        }
    }

    if (tetraVbo_)
        glDeleteBuffers(1, &tetraVbo_);

    if (cubeVbo_)
        glDeleteBuffers(1, &cubeVbo_);

    if (circleVbo_)
        glDeleteBuffers(1, &circleVbo_);

    if (tetraVao_)
        glDeleteVertexArrays(1, &tetraVao_);

    if (cubeVao_)
        glDeleteVertexArrays(1, &cubeVao_);

    if (circleVao_)
        glDeleteVertexArrays(1, &circleVao_);

    if (tetraProgram_)
        glDeleteProgram(tetraProgram_);

    if (textureProgram_)
        glDeleteProgram(textureProgram_);

    if (blendProgram_)
        glDeleteProgram(blendProgram_);

    if (circleProgram_)
        glDeleteProgram(circleProgram_);

    tetraVbo_ = cubeVbo_ = circleVbo_ = 0;
    tetraVao_ = cubeVao_ = circleVao_ = 0;

    tetraProgram_ = textureProgram_ = 0;
    blendProgram_ = circleProgram_ = 0;

    initialized_ = false;
    functionsReady_ = false;
}