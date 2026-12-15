#include "window.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QSlider>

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

    auto makeSlider = [this](int y, int minV, int maxV, int def, const QString &name, auto onChange) {
        auto *label = new QLabel(name, this);
        label->setStyleSheet("QLabel { color: white; }");
        label->move(10, y);
        label->adjustSize();

        auto *valueLabel = new QLabel(QString::number(def), this);
        valueLabel->setStyleSheet("QLabel { color: white; }");
        valueLabel->move(380, y);
        auto *slider = new QSlider(Qt::Horizontal, this);
        slider->setRange(minV, maxV);
        slider->setGeometry(160, y, 200, 20);
        connect(slider, &QSlider::valueChanged, this,
                [valueLabel, onChange](int value) {
                    onChange(value);
                    valueLabel->setText(QString::number(value));
                    valueLabel->adjustSize();
                });
        slider->setValue(def);
    };

    makeSlider(30, 0, 100, 0, "морфинг в сферу", [this](int v) { morph_ = v / 100.f; });
    makeSlider(55, 0, 100, 20, "фоновый свет", [this](int v) { ambient_ = v / 100.f; });
    makeSlider(80, 0, 200, 100, "направленный свет", [this](int v) { dirIntensity_ = v / 100.f; });
    makeSlider(105, 0, 200, 100, "сила прожектора", [this](int v) { spotIntensity_ = v / 100.f; });
    makeSlider(130, 10, 80, 40, "угол прожектора", [this](int v) { spotOuterDeg_ = float(v); });
}

Window::~Window()
{
    program_.reset();
    markerProgram_.reset();
}

void Window::initLightMarkers()
{
    const float point[] = {0.f, 0.f, 0.f};

    markerProgram_ = std::make_unique<QOpenGLShaderProgram>(this);
    markerProgram_->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/marker.vs");
    markerProgram_->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/marker.fs");
    if (!markerProgram_->link()) {
        qDebug() << "Ошибка линковки marker:" << markerProgram_->log();
    }

    markerMvpUniform_ = markerProgram_->uniformLocation("mvp");
    markerColorUniform_ = markerProgram_->uniformLocation("color");

    markerVao_.create();
    markerVao_.bind();
    markerVbo_.create();
    markerVbo_.bind();
    markerVbo_.allocate(point, sizeof(point));
    markerProgram_->bind();
    markerProgram_->enableAttributeArray(0);
    markerProgram_->setAttributeBuffer(0, GL_FLOAT, 0, 3);
    markerProgram_->release();
    markerVao_.release();
    markerVbo_.release();

    glEnable(GL_PROGRAM_POINT_SIZE);
}

void Window::drawLightMarker(const QVector3D &pos, const QVector3D &color)
{
    QMatrix4x4 model;
    model.translate(pos);

    markerProgram_->bind();
    markerProgram_->setUniformValue(markerMvpUniform_, projection_ * view_ * model);
    markerProgram_->setUniformValue(markerColorUniform_, color);
    markerVao_.bind();
    glDrawArrays(GL_POINTS, 0, 1);
    markerVao_.release();
    markerProgram_->release();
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
    int result = loader.loadModel(*gltfmodel_, ":/models/ww2_city.glb");
    if (result != 0) {
        qDebug() << "Ошибка загрузки модели";
    }

    gltfmodel_->translateToCoordinates(0.0, 0.0, 0.0);
    gltfmodel_->fitToBoundingBox(2.0, 2.0, 2.0);
    gltfmodel_->onInit(*program_);

    // Configure uniforms
    modelUniform_ = program_->uniformLocation("model");
    viewUniform_ = program_->uniformLocation("view");
    projectionUniform_ = program_->uniformLocation("projection");
    morphUniform_ = program_->uniformLocation("morph");

    viewPosUniform_ = program_->uniformLocation("view_pos");
    ambientUniform_ = program_->uniformLocation("ambient_strength");

    dirLightDirUniform_ = program_->uniformLocation("dir_light_dir");
    dirLightColorUniform_ = program_->uniformLocation("dir_light_color");
    dirIntensityUniform_ = program_->uniformLocation("dir_intensity");

    spotPosUniform_ = program_->uniformLocation("spot_pos");
    spotDirUniform_ = program_->uniformLocation("spot_dir");
    spotColorUniform_ = program_->uniformLocation("spot_color");
    spotIntensityUniform_ = program_->uniformLocation("spot_intensity");
    spotInnerUniform_ = program_->uniformLocation("spot_inner");
    spotOuterUniform_ = program_->uniformLocation("spot_outer");

    initLightMarkers();

    // Start timer for animation (if needed)
    timer_.start();
    lastTime_ = timer_.elapsed() / 1000.f;

    // Еnable depth test and face culling
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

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
    model_.translate(0, 0, -2.0f);
    model_.scale(0.7f);

    QVector3D modelCenter(0.f, 0.f, -2.0f);

    QVector3D dirLightDir(-0.5f, -1.0f, -0.2f);
    QVector3D dirLightColor(1.0f, 0.9f, 0.5f);
    QVector3D dirMarkerPos = modelCenter - dirLightDir.normalized() * 2.0f;

    float spotAngle = time * 1.0f;
    QVector3D spotPos(std::cos(spotAngle) * 1.8f, 1.0f, std::sin(spotAngle) * 1.8f - 1.5f);
    QVector3D spotDir = (modelCenter - spotPos).normalized();
    QVector3D spotColor(0.4f, 0.7f, 1.5f);

    float spotOuter = std::cos(spotOuterDeg_ * pi / 180.f);
    float spotInner = std::cos((spotOuterDeg_ * 0.5f) * pi / 180.f);

    program_->bind();

    // Update uniform values
    program_->setUniformValue(modelUniform_, model_);
    program_->setUniformValue(viewUniform_, view_);
    program_->setUniformValue(projectionUniform_, projection_);
    program_->setUniformValue(morphUniform_, morph_);

    program_->setUniformValue(viewPosUniform_, cameraPos_);
    program_->setUniformValue(ambientUniform_, ambient_);

    program_->setUniformValue(dirLightDirUniform_, dirLightDir);
    program_->setUniformValue(dirLightColorUniform_, dirLightColor);
    program_->setUniformValue(dirIntensityUniform_, dirIntensity_);

    program_->setUniformValue(spotPosUniform_, spotPos);
    program_->setUniformValue(spotDirUniform_, spotDir);
    program_->setUniformValue(spotColorUniform_, spotColor);
    program_->setUniformValue(spotIntensityUniform_, spotIntensity_);
    program_->setUniformValue(spotInnerUniform_, spotInner);
    program_->setUniformValue(spotOuterUniform_, spotOuter);
    program_->release();

    gltfmodel_->onRender(*program_);

    drawLightMarker(dirMarkerPos, QVector3D(1.0f, 0.85f, 0.2f));
    drawLightMarker(spotPos, QVector3D(0.3f, 0.7f, 1.0f));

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
        setFocus();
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
