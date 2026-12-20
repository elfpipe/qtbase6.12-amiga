#ifndef QAMIGAOPENGLCONTEXT_P_H
#define QAMIGAOPENGLCONTEXT_P_H

#include <QtCore/qhash.h>
#include <qpa/qplatformopenglcontext.h>
#include <qpa/qplatformsurface.h>
#include <QtGui/qsurfaceformat.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <mesa/mesa_defs.h>      // MESA_TODO: check the actual include path
// #include <interfaces/mesa.h>  // MESA_TODO: interface header with IMesa

QT_BEGIN_NAMESPACE

class QAmigaWindow;

class QAmigaOpenGLContext : public QPlatformOpenGLContext
{
public:
    explicit QAmigaOpenGLContext(QOpenGLContext *context);
    ~QAmigaOpenGLContext() override;

    QSurfaceFormat format() const override { return m_format; }
    bool isValid() const override { return m_ctx != nullptr; }
    bool isSharing() const override { return m_context->shareContext() != nullptr; }
    bool makeCurrent(QPlatformSurface *surface) override;
    void doneCurrent() override;
    void swapBuffers(QPlatformSurface *surface) override;
    QFunctionPointer getProcAddress(const char *procName) override;

    MesaContext mesaContext() const { return m_ctx; }

private:
    MesaDrawable drawableFor(QPlatformSurface *surface);
    void releaseDrawable();

    QOpenGLContext *m_context = nullptr;
    QSurfaceFormat m_format;
    MesaContext m_ctx = nullptr;
    MesaDrawable m_drawable = nullptr;
    QPlatformSurface *m_surface = nullptr;
    struct Window *m_boundWindow = nullptr;
    struct Window *m_dummyWindow = nullptr;   // for offscreen/dummy surfaces

    static int s_refCount;
};

QT_END_NAMESPACE
#endif