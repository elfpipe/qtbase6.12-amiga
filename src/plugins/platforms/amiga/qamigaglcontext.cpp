#include "qamigaglcontext.h"
#include "qamigawindow.h"
#include "qamigaoffscreensurface.h"

#include <QtCore/qdebug.h>
#include <stdint.h>

QT_BEGIN_NAMESPACE

struct Library *MesaBase = nullptr;
struct MesaIFace *IMesa = nullptr;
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

MesaDrawable QAmigaOpenGLContext::createDrawable(struct Window *win)
{
    auto bits = [](int v, int def) -> uint32 { return v > 0 ? uint32(v) : uint32(def); };

    struct TagItem tags[] = {
        { MESA_DRAWABLE_RED_BITS,        bits(m_format.redBufferSize(), 8) },
        { MESA_DRAWABLE_GREEN_BITS,      bits(m_format.greenBufferSize(), 8) },
        { MESA_DRAWABLE_BLUE_BITS,       bits(m_format.blueBufferSize(), 8) },
        { MESA_DRAWABLE_ALPHA_BITS,      bits(m_format.alphaBufferSize(), 8) },
        { MESA_DRAWABLE_DEPTH_BITS,      bits(m_format.depthBufferSize(), 24) },
        { MESA_DRAWABLE_STENCIL_BITS,    bits(m_format.stencilBufferSize(), 8) },
        { MESA_DRAWABLE_SAMPLES,         bits(m_format.samples(), 0) },
        { MESA_DRAWABLE_DOUBLE_BUFFERED, TRUE },
        { TAG_DONE, 0 }
    };

    MesaDrawable d = nullptr;
    MesaStatus st = IMesa->MesaCreateWindowDrawable(win, tags, &d);
    if (st != MESA_STATUS_OK || !d) {
        qWarning("MesaCreateWindowDrawable failed, status %d", int(st));
        return nullptr;
    }
    return d;
}

QAmigaOpenGLContext::QAmigaOpenGLContext(QOpenGLContext *context)
    : m_context(context), m_format(context->format())
{
    if (!openMesa()) {
        qWarning("mesa.library not found or wrong version");
        return;
    }
    ++s_refCount;

    m_dummyWindow = IIntuition->OpenWindowTags(nullptr,
        WA_Title,           "",
        WA_SimpleRefresh,   TRUE,
        WA_InnerWidth,      64,
        WA_InnerHeight,     64,
        WA_BackFill,        LAYERS_NOBACKFILL,
        WA_Hidden,          TRUE,
        TAG_DONE);
    if (!m_dummyWindow) {
        qWarning("Could not open dummy window for Mesa context");
        return;
    }

    m_dummyDrawable = createDrawable(m_dummyWindow);
    if (!m_dummyDrawable)
        return;

    const bool gles = m_format.renderableType() == QSurfaceFormat::OpenGLES;

    MesaContext shareCtx = nullptr;
    if (QOpenGLContext *sc = context->shareContext())
        if (auto *h = static_cast<QAmigaOpenGLContext *>(sc->handle()))
            shareCtx = h->m_ctx;

    MesaAPI api = gles ? MESA_API_GLES2 : MESA_API_OPENGL;
    MesaProfile profile = gles ? MESA_PROFILE_ES
        : (m_format.profile() == QSurfaceFormat::CoreProfile ? MESA_PROFILE_CORE
                                                             : MESA_PROFILE_COMPATIBILITY);
    uint32 major = gles ? 2 : 2;
    uint32 minor = gles ? 0 : 1;
    if (m_format.majorVersion() > 0) {
        major = uint32(m_format.majorVersion());
        minor = uint32(m_format.minorVersion() >= 0 ? m_format.minorVersion() : 0);
    }

    struct TagItem tags[] = {
        { MESA_CONTEXT_API,           uint32(api) },
        { MESA_CONTEXT_PROFILE,       uint32(profile) },
        { MESA_CONTEXT_MAJOR_VERSION, major },
        { MESA_CONTEXT_MINOR_VERSION, minor },
        { MESA_CONTEXT_FLAGS,         0 },
        { shareCtx ? MESA_CONTEXT_SHARE_WITH : TAG_IGNORE, uint32((uintptr_t)shareCtx) },
        { TAG_DONE, 0 }
    };

    MesaStatus st = IMesa->MesaCreateContext(m_dummyDrawable, tags, &m_ctx);
    if (st != MESA_STATUS_OK || !m_ctx) {
        qWarning("MesaCreateContext failed, status %d", int(st));
        m_ctx = nullptr;
        return;
    }

    m_format.setRenderableType(gles ? QSurfaceFormat::OpenGLES : QSurfaceFormat::OpenGL);
    m_format.setVersion(int(major), int(minor));
    if (!gles && major >= 3)
        m_format.setProfile(profile == MESA_PROFILE_CORE ? QSurfaceFormat::CoreProfile
                                                         : QSurfaceFormat::CompatibilityProfile);
}

QAmigaOpenGLContext::~QAmigaOpenGLContext()
{
    doneCurrent();
    if (IMesa) {
        if (m_ctx)
            IMesa->MesaDestroyContext(m_ctx);
        destroyWindowDrawable();
        if (m_dummyDrawable)
            IMesa->MesaDestroyDrawable(m_dummyDrawable);
    }
    if (m_dummyWindow)
        IIntuition->CloseWindow(m_dummyWindow);
    if (s_refCount > 0 && --s_refCount == 0)
        closeMesa();
}

void QAmigaOpenGLContext::destroyWindowDrawable()
{
    if (m_windowDrawable && IMesa)
        IMesa->MesaDestroyDrawable(m_windowDrawable);
    m_windowDrawable = nullptr;
    m_boundWindow = nullptr;
    m_dirty = false;
}

MesaDrawable QAmigaOpenGLContext::drawableFor(QPlatformSurface *surface)
{
    struct Window *win = nullptr;
    if (auto *w = dynamic_cast<QAmigaWindow *>(surface))
        win = w->intuitionWindow();
    else if (auto *o = dynamic_cast<QAmigaOffscreenSurface *>(surface))
        win = o->nativeHandle();

    if (!win || win == m_dummyWindow)
        return m_dummyDrawable;

    if (m_windowDrawable && win == m_boundWindow && !m_dirty)
        return m_windowDrawable;

    // The old drawable may still be current: release before destroying it.
    if (m_windowDrawable) {
        IMesa->MesaUnbindCurrent();
        m_isCurrent = false;
        destroyWindowDrawable();
    }

    m_windowDrawable = createDrawable(win);
    if (m_windowDrawable)
        m_boundWindow = win;
    return m_windowDrawable;
}

bool QAmigaOpenGLContext::makeCurrent(QPlatformSurface *surface)
{
    if (!m_ctx || !IMesa)
        return false;

    MesaDrawable d = drawableFor(surface);
    if (!d)
        return false;

    MesaStatus st = IMesa->MesaMakeCurrent(m_ctx, d, d);
    if (st == MESA_STATUS_DRAWABLE_CHANGED) {
        // Window resized or moved: rebuild the drawable and try once more
        m_dirty = true;
        d = drawableFor(surface);
        if (!d)
            return false;
        st = IMesa->MesaMakeCurrent(m_ctx, d, d);
    }
    if (st != MESA_STATUS_OK) {
        qWarning("MesaMakeCurrent failed, status %d", int(st));
        return false;
    }
    m_activeDrawable = d;
    m_isCurrent = true;
    return true;
}

void QAmigaOpenGLContext::doneCurrent()
{
    if (m_isCurrent && IMesa)
        IMesa->MesaUnbindCurrent();
    m_isCurrent = false;
}

void QAmigaOpenGLContext::swapBuffers(QPlatformSurface *surface)
{
    Q_UNUSED(surface);
    if (!IMesa || !m_activeDrawable)
        return;
    MesaStatus st = IMesa->MesaSwapBuffers(m_activeDrawable);
    if (st == MESA_STATUS_DRAWABLE_CHANGED)
        m_dirty = true;            // rebuilt on the next makeCurrent()
    else if (st != MESA_STATUS_OK)
        qWarning("MesaSwapBuffers failed, status %d", int(st));
}

QFunctionPointer QAmigaOpenGLContext::getProcAddress(const char *procName)
{
    if (!IMesa)
        return nullptr;
    return QFunctionPointer(IMesa->MesaGetProcAddress(procName));
}

QT_END_NAMESPACE