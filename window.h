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

class Window : public OpenGLWidget
{
    Q_OBJECT

public:
    Window();
    ~Window();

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
    GLint viewPosUniform_ = -1;
    GLint lightPosUniform_ = -1;
    GLint lightColorUniform_ = -1;

    GLint modelUniform_ = -1;
    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;

    QElapsedTimer timer_;
    float lastTime_ = 0.f;

    QMatrix4x4 model_;
    QMatrix4x4 view_;
    QMatrix4x4 projection_;

    std::unique_ptr<GltfModel> gltfmodel_;

    QOpenGLBuffer vbo_{QOpenGLBuffer::Type::VertexBuffer};
    QOpenGLBuffer ibo_{QOpenGLBuffer::Type::IndexBuffer};
    QOpenGLVertexArrayObject vao_;

    std::unique_ptr<QOpenGLShaderProgram> program_;

    bool animated_ = true;

    // camera
    QVector3D cameraPos_ = QVector3D(0.f, 0.f, 0.f);
    float yaw_ = -90.f;
    float pitch_ = 0.f;

    bool keyW_ = false;
    bool keyA_ = false;
    bool keyS_ = false;
    bool keyD_ = false;
    bool keyUp_ = false;

    bool looking_ = false;
    QPoint lastMousePos_;
};
