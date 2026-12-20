#include "qamigaglcontext.h"
#include "qamigawindow.h"
#include "qamigaoffscreensurface.h"

#include <QtCore/qdebug.h>

QT_BEGIN_NAMESPACE

struct Library *MesaBase = nullptr;
struct MesaIFace *IMesa = nullptr;     // MESA_TODO: real interface struct name
int QAmigaOpenGLContext::s_refCount = 0;

static bool openMesa()
{
    if (IMesa)
        return true;
    MesaBase = IExec->OpenLibrary(MESA_LIBRARY_NAME, MESA_LIBRARY_VERSION);
    if (MesaBase)
        IMesa = (struct MesaIFace *)IExec->GetInterface(
            MesaBase, MESA_MAIN_INTERFACE_NAME, MESA_MAIN_INTERFACE_VERSION, nullptr);
    if (!IMesa) {
        if (MesaBase) { IExec->CloseLibrary(MesaBase); MesaBase = nullptr; }
        return false;
    }
    return true;
}

static void closeMesa()
{
    if (IMesa) { IExec->DropInterface((struct Interface *)IMesa); IMesa = nullptr; }
    if (MesaBase) { IExec->CloseLibrary(MesaBase); MesaBase = nullptr; }
}

QAmigaOpenGLContext::QAmigaOpenGLContext(QOpenGLContext *context)
    : m_context(context), m_format(context->format())
{
    if (!openMesa()) {
        qWarning("mesa.library not found or wrong version");
        return;
    }
    ++s_refCount;

    const bool gles = m_format.renderableType() == QSurfaceFormat::OpenGLES;
    QAmigaOpenGLContext *shareCtx = nullptr;
    if (QOpenGLContext *sc = context->shareContext())
        shareCtx = static_cast<QAmigaOpenGLContext *>(sc->handle());

    MesaAPI api = gles ? MESA_API_GLES2 : MESA_API_OPENGL;
    MesaProfile profile = gles ? MESA_PROFILE_ES
        : (m_format.profile() == QSurfaceFormat::CoreProfile ? MESA_PROFILE_CORE
                                                             : MESA_PROFILE_COMPATIBILITY);
    // For GL, an unset version (-1) shouldn't be passed through; use 2.1 as a floor.
    uint32 major = m_format.majorVersion() > 0 ? m_format.majorVersion() : (gles ? 2 : 2);
    uint32 minor = m_format.majorVersion() > 0 ? m_format.minorVersion() : (gles ? 0 : 1);

    struct TagItem tags[] = {
        { MESA_CONTEXT_API,           (uint32)api },
        { MESA_CONTEXT_PROFILE,       (uint32)profile },
        { MESA_CONTEXT_MAJOR_VERSION, major },
        { MESA_CONTEXT_MINOR_VERSION, minor },
        { MESA_CONTEXT_FLAGS,         0 },
        { shareCtx && shareCtx->m_ctx ? MESA_CONTEXT_SHARE_WITH : TAG_IGNORE,
                                      (uint32)(shareCtx ? shareCtx->m_ctx : nullptr) },
        { TAG_DONE, 0 }
    };

    MesaStatus status = MESA_STATUS_OK;
    // MESA_TODO: replace with the real call and signature
    // m_ctx = IMesa->MesaCreateContext(tags, &status);
    if (!m_ctx) {
        qWarning("Mesa context creation failed, status %d", (int)status);
        return;
    }

    // Reflect what we actually requested back to Qt
    m_format.setRenderableType(gles ? QSurfaceFormat::OpenGLES : QSurfaceFormat::OpenGL);
    m_format.setVersion(major, minor);
}

QAmigaOpenGLContext::~QAmigaOpenGLContext()
{
    doneCurrent();
    releaseDrawable();
    // MESA_TODO: if (m_ctx) IMesa->MesaDestroyContext(m_ctx);
    if (m_dummyWindow) IIntuition->CloseWindow(m_dummyWindow);
    if (s_refCount > 0 && --s_refCount == 0)
        closeMesa();
}

MesaDrawable QAmigaOpenGLContext::drawableFor(QPlatformSurface *surface)
{
    struct Window *win = nullptr;
    if (auto *w = dynamic_cast<QAmigaWindow *>(surface))
        win = w->intuitionWindow();
    else if (auto *o = dynamic_cast<QAmigaOffscreenSurface *>(surface))
        win = o->nativeHandle();

    if (!win) {
        if (!m_dummyWindow) {
            m_dummyWindow = IIntuition->OpenWindowTags(nullptr,
                WA_InnerWidth, 64, WA_InnerHeight, 64,
                WA_Hidden, TRUE, WA_BackFill, LAYERS_NOBACKFILL, TAG_DONE);
        }
        win = m_dummyWindow;
    }
    if (!win)
        return nullptr;

    if (m_drawable && win == m_boundWindow)
        return m_drawable;       // unchanged, keep it

    releaseDrawable();

    struct TagItem tags[] = {
        { MESA_DRAWABLE_RED_BITS,      (uint32)(m_format.redBufferSize()   > 0 ? m_format.redBufferSize()   : 8) },
        { MESA_DRAWABLE_GREEN_BITS,    (uint32)(m_format.greenBufferSize() > 0 ? m_format.greenBufferSize() : 8) },
        { MESA_DRAWABLE_BLUE_BITS,     (uint32)(m_format.blueBufferSize()  > 0 ? m_format.blueBufferSize()  : 8) },
        { MESA_DRAWABLE_ALPHA_BITS,    (uint32)(m_format.alphaBufferSize() > 0 ? m_format.alphaBufferSize() : 8) },
        { MESA_DRAWABLE_DEPTH_BITS,    (uint32)(m_format.depthBufferSize() > 0 ? m_format.depthBufferSize() : 24) },
        { MESA_DRAWABLE_STENCIL_BITS,  (uint32)(m_format.stencilBufferSize() > 0 ? m_format.stencilBufferSize() : 8) },
        { MESA_DRAWABLE_SAMPLES,       (uint32)(m_format.samples() > 0 ? m_format.samples() : 0) },
        { MESA_DRAWABLE_DOUBLE_BUFFERED, TRUE },
        { TAG_DONE, 0 }
    };

    MesaStatus status = MESA_STATUS_OK;
    // MESA_TODO: create a drawable for `win`
    // m_drawable = IMesa->MesaCreateDrawable(win, tags, &status);
    if (!m_drawable) {
        qWarning("Mesa drawable creation failed, status %d", (int)status);
        return nullptr;
    }
    m_boundWindow = win;
    return m_drawable;
}

void QAmigaOpenGLContext::releaseDrawable()
{
    // MESA_TODO: if (m_drawable) IMesa->MesaDestroyDrawable(m_drawable);
    m_drawable = nullptr;
    m_boundWindow = nullptr;
}

bool QAmigaOpenGLContext::makeCurrent(QPlatformSurface *surface)
{
    if (!m_ctx)
        return false;
    MesaDrawable d = drawableFor(surface);
    if (!d)
        return false;
    m_surface = surface;

    MesaStatus status = MESA_STATUS_OK;
    // MESA_TODO: status = IMesa->MesaMakeCurrent(m_ctx, d);
    if (status == MESA_STATUS_DRAWABLE_CHANGED) {
        // Window was resized or moved to another screen: rebuild and retry once
        releaseDrawable();
        d = drawableFor(surface);
        // MESA_TODO: status = IMesa->MesaMakeCurrent(m_ctx, d);
    }
    return status == MESA_STATUS_OK;
}

void QAmigaOpenGLContext::doneCurrent()
{
    // MESA_TODO: IMesa->MesaMakeCurrent(nullptr, nullptr);  // or a dedicated release call
}

void QAmigaOpenGLContext::swapBuffers(QPlatformSurface *surface)
{
    Q_UNUSED(surface);
    // Don't call makeCurrent() here. Qt has already made the context current.
    // MESA_TODO: IMesa->MesaSwapBuffers(m_drawable);
}

QFunctionPointer QAmigaOpenGLContext::getProcAddress(const char *procName)
{
    // MESA_TODO: confirm the signature; the header says it returns MesaGLProc
    // return QFunctionPointer(IMesa->MesaGetProcAddress(procName));
    Q_UNUSED(procName);
    return nullptr;
}

QT_END_NAMESPACE