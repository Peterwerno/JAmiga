/*
 * WBMode.c - gives the Workbench another size and more colours on AROS
 *
 * For the hard disk image, which has no Prefs and no IPrefs: with a graphics
 * card AROS opens its Workbench with 800x600. This command tells Intuition
 * the wanted mode, as IPrefs does. It must be called before the first window
 * opens. Without a graphics card, and on AmigaOS, it does nothing.
 *
 * Usage: WBMode <width> <height> <depth>, e.g. WBMode 1024 768 24
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <exec/types.h>
#include <dos/dos.h>
#include <graphics/gfx.h>
#include <graphics/displayinfo.h>
#include <graphics/modeid.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

/* intuition/iprefs.h of AROS */
#define IPREFS_TYPE_SCREENMODE 1
struct IScreenModePrefs {
    ULONG displayID;
    UWORD width, height, depth, control;
};

/* A private function of Intuition, number 96 */
static ULONG SetIPrefs(APTR data, ULONG length, ULONG type) {
    register ULONG result __asm("d0") = length;
    register ULONG kind __asm("d1") = type;
    register APTR prefs __asm("a0") = data;
    register struct Library *base __asm("a6") = (struct Library *)IntuitionBase;
    __asm volatile("jsr a6@(-576:W)" : "+r"(result), "+r"(kind), "+r"(prefs) : "r"(base) : "a1", "cc", "memory");
    return result;
}

int main(void) {
    LONG args[3] = { 0, 0, 0 };
    LONG width, height, depth;
    struct RDArgs *rd;
    struct DimensionInfo dim;
    struct IScreenModePrefs prefs;
    struct Library *aros;
    ULONG id = INVALID_ID, best = INVALID_ID;
    LONG size = 0, w, h;

    aros = OpenLibrary((CONST_STRPTR)"aros.library", 0);
    if(!aros) return RETURN_OK;
    CloseLibrary(aros);

    rd = ReadArgs((CONST_STRPTR)"WIDTH/N/A,HEIGHT/N/A,DEPTH/N/A", args, NULL);
    if(!rd) return RETURN_ERROR;
    width = *(LONG *)args[0];
    height = *(LONG *)args[1];
    depth = *(LONG *)args[2];
    FreeArgs(rd);

    // The smallest mode that is large enough; the chips have no such depth
    while((id = NextDisplayInfo(id)) != INVALID_ID) {
        if(!GetDisplayInfoData(NULL, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, id)) continue;
        w = dim.Nominal.MaxX - dim.Nominal.MinX + 1;
        h = dim.Nominal.MaxY - dim.Nominal.MinY + 1;
        if(dim.MaxDepth < depth || w < width || h < height) continue;
        if(best == INVALID_ID || w * h < size) {
            best = id;
            size = w * h;
            prefs.width = w;
            prefs.height = h;
            prefs.depth = dim.MaxDepth;
        }
    }
    if(best == INVALID_ID) return RETURN_WARN;
    prefs.displayID = best;
    prefs.control = 0;
    return SetIPrefs(&prefs, sizeof(prefs), IPREFS_TYPE_SCREENMODE) ? RETURN_OK : RETURN_WARN;
}
