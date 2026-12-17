#pragma once

#include "gltfloader/gltfloader.h"
#include "openglwidget.h"

#include <QElapsedTimer>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QPoint>
#include <QVector3D>

#include <memory>
#include <vector>

class Window : public OpenGLWidget
{
    Q_OBJECT

public:
    Window();
    ~Window() override;

    void onInit() override;
    void onRender() override;
    void onResize(size_t width, size_t height) override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void initLightMarkers();
    void drawLightMarker(const QVector3D &pos, const QVector3D &color);
    void initSsao();
    void resizeSsao(int w, int h);

    GLint viewPosUniform_ = -1;

    GLint dirLightDirUniform_ = -1;
    GLint dirLightColorUniform_ = -1;
    GLint spotPosUniform_ = -1;
    GLint spotDirUniform_ = -1;
    GLint spotColorUniform_ = -1;
    GLint spotInnerUniform_ = -1;
    GLint spotOuterUniform_ = -1;

    GLint modelUniform_ = -1;
    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;

    QElapsedTimer timer_;
    float lastTime_ = 0.f;

    QMatrix4x4 model_;
    QMatrix4x4 view_;
    QMatrix4x4 projection_;

    GLint dirIntensityUniform_ = -1;
    GLint spotIntensityUniform_ = -1;
    GLint ambientUniform_ = -1;
    GLint morphUniform_ = -1;

    std::unique_ptr<GltfModel> gltfmodel_;

    std::unique_ptr<QOpenGLShaderProgram> program_;

    std::unique_ptr<QOpenGLShaderProgram> markerProgram_;
    QOpenGLVertexArrayObject markerVao_;
    QOpenGLBuffer markerVbo_{QOpenGLBuffer::Type::VertexBuffer};
    GLint markerMvpUniform_ = -1;
    GLint markerColorUniform_ = -1;

    bool animated_ = true;

    float morph_ = 0.f;
    float ambient_ = 0.2f;
    float dirIntensity_ = 1.f;
    float spotIntensity_ = 1.f;
    float spotOuterDeg_ = 40.f;

    // camera
    QVector3D cameraPos_ = QVector3D(0.f, 0.5f, 2.5f);
    float yaw_ = -90.f;
    float pitch_ = -10.f;

    bool keyW_ = false;
    bool keyA_ = false;
    bool keyS_ = false;
    bool keyD_ = false;
    bool keyUp_ = false;

    bool looking_ = false;
    QPoint lastMousePos_;

    std::unique_ptr<QOpenGLShaderProgram> ssaoProg_;
    std::unique_ptr<QOpenGLShaderProgram> composeProg_;
    QOpenGLVertexArrayObject quadVao_;
    QOpenGLBuffer quadVbo_{QOpenGLBuffer::Type::VertexBuffer};
    GLuint sceneFbo_ = 0;
    GLuint colorTex_ = 0;
    GLuint depthTex_ = 0;
    GLuint ssaoFbo_ = 0;
    GLuint ssaoTex_ = 0;
    std::unique_ptr<QOpenGLShaderProgram> blurProg_;
    GLuint blurFbo_ = 0;
    GLuint blurTex_ = 0;
    int blurRadius_ = 2;
    int fbW_ = 0;
    int fbH_ = 0;
    std::vector<QVector3D> kernel_;
    int ssaoSamples_ = 32;
    float ssaoRadius_ = 0.2f;
    int showAo_ = 0;
};
