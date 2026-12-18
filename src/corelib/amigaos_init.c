#include <proto/exec.h>
#include <proto/dos.h>

#define EXPORT __attribute__((visibility("default")))

EXPORT struct Library  *DOSBase = NULL;
EXPORT struct DOSIFace *IDOS    = NULL;

static struct ExecIFace *my_iexec(void)
{
    return (struct ExecIFace *)((struct ExecBase *)*(struct ExecBase **)4)->MainInterface;
}

static void __attribute__((constructor)) amiga_open_dos(void)
{
    struct ExecIFace *ie = my_iexec();
    DOSBase = ie->OpenLibrary("dos.library", 50);
    if (DOSBase)
        IDOS = (struct DOSIFace *)ie->GetInterface(DOSBase, "main", 1, NULL);
}

static void __attribute__((destructor)) amiga_close_dos(void)
{
    struct ExecIFace *ie = my_iexec();
    if (IDOS)    ie->DropInterface((struct Interface *)IDOS);
    if (DOSBase) ie->CloseLibrary(DOSBase);
}