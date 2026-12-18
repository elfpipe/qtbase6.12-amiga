#include <proto/exec.h>
#include <interfaces/mesa.h>   // or <proto/mesa.h>, whichever your SDK has

#define EXPORT __attribute__((visibility("default")))

extern "C" {

// Referenced by libGL.a stubs. NULL until amiga_mesa_open() succeeds.
EXPORT struct Library   *MesaBase = NULL;
EXPORT struct MesaIFace *IMesa    = NULL;

static int mesa_refs = 0;

EXPORT bool amiga_mesa_open(void)
{
    if (IMesa) { ++mesa_refs; return true; }

    MesaBase = IExec->OpenLibrary("mesa.library", 1);
    if (!MesaBase)
        return false;

    IMesa = (struct MesaIFace *)IExec->GetInterface(MesaBase, "main", 1, NULL);
    if (!IMesa) {
        IExec->CloseLibrary(MesaBase);
        MesaBase = NULL;
        return false;
    }
    mesa_refs = 1;
    return true;
}

EXPORT void amiga_mesa_close(void)
{
    if (!IMesa || --mesa_refs > 0) return;
    IExec->DropInterface((struct Interface *)IMesa);
    IExec->CloseLibrary(MesaBase);
    IMesa = NULL;
    MesaBase = NULL;
}

EXPORT bool amiga_mesa_available(void) { return IMesa != NULL; }

} // extern "C"