#ifndef QAMIGAOPENGLCONTEXT_P_H
#define QAMIGAOPENGLCONTEXT_P_H

#include <QtCore/qhash.h>
#include <qpa/qplatformopenglcontext.h>
#include <qpa/qplatformsurface.h>
#include <QtGui/qsurfaceformat.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/mesa.h>     // the header you just sent (adjust the path if needed)

QT_BEGIN_NAMESPACE

extern struct Library *MesaBase;
extern struct MesaIFace *IMesa;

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
    MesaDrawable createDrawable(struct Window *win);
    MesaDrawable drawableFor(QPlatformSurface *surface);
    void destroyWindowDrawable();

    QOpenGLContext *m_context = nullptr;
    QSurfaceFormat m_format;
    MesaContext m_ctx = nullptr;

    // Hidden window + drawable the context is created against. Also used for
    // surfaces that have no native window (e.g. QOffscreenSurface without a handle).
    struct Window *m_dummyWindow = nullptr;
    MesaDrawable m_dummyDrawable = nullptr;

    // Drawable for the most recent real window surface
    MesaDrawable m_windowDrawable = nullptr;
    struct Window *m_boundWindow = nullptr;
    bool m_dirty = false;            // set when Mesa reports DRAWABLE_CHANGED

    MesaDrawable m_activeDrawable = nullptr;   // what swapBuffers should present
    bool m_isCurrent = false;

    static int s_refCount;
};

QT_END_NAMESPACE
#endif