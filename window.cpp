#include "window.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>

#include <cmath>

namespace {
constexpr float pi = 3.14159265f;
}

Window::Window()
{
    setFocusPolicy(Qt::StrongFocus);
    // Add label for FPS
    auto *fpsLabel = new QLabel("FPS: 0", this);
    fpsLabel->setStyleSheet("QLabel { color: white; }");
    fpsLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    fpsLabel->adjustSize();
    fpsLabel->move(0, 0);
    fpsLabel->raise();

    connect(this, &Window::fpsUpdated, [fpsLabel](double fps) {
        fpsLabel->setText(QString("FPS: %1").arg(fps, 0, 'f', 0));
        fpsLabel->adjustSize();
    });
}

Window::~Window()
{
    program_.reset();
}

void Window::onInit()
{
    // Configure shaders
    program_ = std::make_unique<QOpenGLShaderProgram>(this);
    program_->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/template.vs");
    program_->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/template.fs");
    if (!program_->link()) {
        qDebug() << "Ошибка линковки:" << program_->log();
    }
    program_->bind();

    // models/christmas_village.glb
    // models/coliseum.glb
    // models/portal_gun.glb
    // models/floating_fox.glb

    gltfmodel_ = std::make_unique<GltfModel>();
    GltfLoader loader = GltfLoader();
    int result = loader.loadModel(*gltfmodel_, ":/models/floating_fox.glb");
    if (result != 0) {
        qDebug() << "Ошибка загрузки модели";
    }

    gltfmodel_->translateToCoordinates(0.0, 0.0, 0.0);
    gltfmodel_->fitToBoundingBox(1.0, 1.0, 1.0);
    gltfmodel_->onInit(*program_);

    // Configure uniforms
    modelUniform_ = program_->uniformLocation("model");
    viewUniform_ = program_->uniformLocation("view");
    projectionUniform_ = program_->uniformLocation("projection");

    viewPosUniform_ = program_->uniformLocation("view_pos");
    lightPosUniform_ = program_->uniformLocation("light_pos");
    lightColorUniform_ = program_->uniformLocation("light_color");

    program_->setUniformValue(lightColorUniform_, QVector3D(1.0f, 1.0f, 0.8f));

    // Start timer for animation (if needed)
    timer_.start();
    lastTime_ = timer_.elapsed() / 1000.f;

    // Еnable depth test and face culling
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Opaque clear color (Wayland alpha compositing)
    glClearColor(0.f, 0.f, 0.f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Window::onRender()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float time = timer_.elapsed() / 1000.f;
    float dt = time - lastTime_;
    lastTime_ = time;

    float yawRad = yaw_ * pi / 180.f;
    float pitchRad = pitch_ * pi / 180.f;

    QVector3D front; // сферические координаты
    front.setX(std::cos(yawRad) * std::cos(pitchRad));
    front.setY(std::sin(pitchRad));
    front.setZ(std::sin(yawRad) * std::cos(pitchRad));
    front.normalize();

    QVector3D up(0.f, 1.f, 0.f);
    QVector3D right = QVector3D::crossProduct(front, up).normalized();

    if (dt > 0.05f){
      dt = 0.05f;
    }
    float speed = 2.f * dt;
    if (keyW_)
        cameraPos_ += front * speed;
    if (keyS_)
        cameraPos_ -= front * speed;
    if (keyA_)
        cameraPos_ -= right * speed;
    if (keyD_)
        cameraPos_ += right * speed;
    if (keyUp_)
        cameraPos_ += up * speed;

    if (QGuiApplication::keyboardModifiers() & Qt::ShiftModifier){

      cameraPos_ -= up * speed;
    }

    view_.setToIdentity();
    view_.lookAt(cameraPos_, cameraPos_ + front, up);

    model_.setToIdentity();
    model_.translate(0, 0, -1.5);
    model_.rotate(90, 1, 0, 0);

    // Bind shader program
    program_->bind();

    // Update uniform values
    program_->setUniformValue(modelUniform_, model_);
    program_->setUniformValue(viewUniform_, view_);
    program_->setUniformValue(projectionUniform_, projection_);

    program_->setUniformValue(viewPosUniform_, cameraPos_);

    if (animated_) {
        float lightXPos = std::sin(time * 2.0f);
        program_->setUniformValue(lightPosUniform_, QVector3D(lightXPos, -0.5f, 0.0f));
    }

    program_->release();

    gltfmodel_->onRender(*program_);

    if (animated_)
        update();
}

void Window::onResize(const size_t width, const size_t height)
{
    // Configure viewport
    glViewport(0, 0, static_cast<GLint>(width), static_cast<GLint>(height));

    // Configure matrix
    const auto aspect = (float)width / (float)(height ? height : 1);
    const auto zNear = 0.1f;
    const auto zFar = 100.0f;
    const auto fov = 60.0f;
    projection_.setToIdentity();
    projection_.perspective(fov, aspect, zNear, zFar);
}

void Window::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_W) keyW_ = true;
    if (event->key() == Qt::Key_A) keyA_ = true;
    if (event->key() == Qt::Key_S) keyS_ = true;
    if (event->key() == Qt::Key_D) keyD_ = true;
    if (event->key() == Qt::Key_Space) keyUp_ = true;

    QOpenGLWidget::keyPressEvent(event);
}

void Window::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_W){
        keyW_ = false;
    }
    if (event->key() == Qt::Key_A){
        keyA_ = false;
    }
    if (event->key() == Qt::Key_S){
        keyS_ = false;
    }
    if (event->key() == Qt::Key_D){
        keyD_ = false;
    }
    if (event->key() == Qt::Key_Space){
        keyUp_ = false;
    }

    QOpenGLWidget::keyReleaseEvent(event);
}

void Window::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        looking_ = true;
        setCursor(Qt::BlankCursor);
        QPoint center(width() / 2, height() / 2);
        QCursor::setPos(mapToGlobal(center));
        lastMousePos_ = center;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void Window::mouseMoveEvent(QMouseEvent *event)
{
    if (looking_) {
        QPoint center(width() / 2, height() / 2);
        QPoint delta = event->pos() - center;

        if (!delta.isNull()) {
            yaw_ += delta.x() * 0.15f;
            pitch_ -= delta.y() * 0.15f;

            QCursor::setPos(mapToGlobal(center));
        }
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

void Window::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        looking_ = false;
        unsetCursor();
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}
