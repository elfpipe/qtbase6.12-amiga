// gltest.cpp
#include <QGuiApplication>
#include <QOpenGLWindow>
#include <QOpenGLFunctions>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QDebug>

class W : public QOpenGLWindow, protected QOpenGLFunctions {
    int frame = 0;
protected:
    void initializeGL() override {
        initializeOpenGLFunctions();
        qInfo() << "GL_VENDOR  " << (const char *)glGetString(GL_VENDOR);
        qInfo() << "GL_RENDERER" << (const char *)glGetString(GL_RENDERER);
        qInfo() << "GL_VERSION " << (const char *)glGetString(GL_VERSION);
        qInfo() << "format     " << context()->format();
    }
    void resizeGL(int w, int h) override {
        qInfo() << "resize" << w << h;
    }
    void paintGL() override {
        float t = (frame++ % 120) / 120.0f;
        glClearColor(t, 1.0f - t, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        GLenum err = glGetError();
        if (err && frame < 10)
            qWarning("glGetError = 0x%x", err);
        update();                          // continuous repaint
    }
};

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "amiga");
    if (!qEnvironmentVariableIsSet("QT_QPA_FONTDIR"))
        qputenv("QT_QPA_FONTDIR", "/fonts/_TrueType");

    // GLMODE = es (default) | compat | core
    const QByteArray mode = qgetenv("GLMODE");
    QSurfaceFormat f;
    if (mode == "compat") {
        f.setRenderableType(QSurfaceFormat::OpenGL);
        f.setVersion(2, 1);
        f.setProfile(QSurfaceFormat::CompatibilityProfile);
    } else if (mode == "core") {
        f.setRenderableType(QSurfaceFormat::OpenGL);
        f.setVersion(3, 3);
        f.setProfile(QSurfaceFormat::CoreProfile);
    } else {
        f.setRenderableType(QSurfaceFormat::OpenGLES);
        f.setVersion(2, 0);
    }
    QSurfaceFormat::setDefaultFormat(f);

    QGuiApplication app(argc, argv);
    W w;
    w.resize(640, 480);
    w.show();
QSurface *s = &w;
qInfo() << "window surface ptr =" << (void *)s
        << "type =" << int(w.surfaceType())
        << "supportsOpenGL =" << w.supportsOpenGL();    return app.exec();
}