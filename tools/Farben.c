/*
 * Farben.c - starts a program on a screen with more colours
 *
 * JAmiga opens its windows on the default public screen and chooses the
 * colours of pictures for it. This command opens a public screen of its own,
 * makes it the default one, runs a program in the shell and closes the
 * screen when the program has ended.
 *
 * Usage: Farben <colours> <command>, e.g. Farben 256 Bilder
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <graphics/gfx.h>
#include <graphics/displayinfo.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#define NAME "JAMIGA"

/* AROS does not set the flag, so ask the chips: Alice has the numbers 22, 23
 * (PAL) and 32, 33 (NTSC), Lisa has F8. A real Kickstart without SetPatch
 * refuses a deep screen, then OpenPublic() is tried with less. */
static BOOL HaveAGA(void) {
    volatile UWORD *vposr = (volatile UWORD *)0xDFF004, *lisaid = (volatile UWORD *)0xDFF07C;
    return (GfxBase->ChipRevBits0 & GFXF_AA_LISA) || ((*vposr >> 8) & 0x6E) == 0x22 || (*lisaid & 0xFF) == 0xF8;
}

/* How many bitplanes these chips show in hires: 4, with AGA 8. (AROS opens a
 * deeper screen on an A500, too, but it cannot be seen.) */
static int MaxDepth(void) {
    struct DimensionInfo dim;
    int depth = 8;
    if(!HaveAGA()) return 4;
    if(GetDisplayInfoData(NULL, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, HIRES_KEY) && dim.MaxDepth < depth) depth = dim.MaxDepth;
    return depth;
}

static struct Screen *OpenPublic(int depth, int width, int height, ULONG *error) {
    static UWORD pens[] = { (UWORD)~0 };
    struct TagItem tags[] = {
        { SA_Depth, depth },
        { SA_DisplayID, HIRES_KEY },
        { SA_Width, width },
        { SA_Height, height },
        { SA_PubName, (ULONG)NAME },
        { SA_Title, (ULONG)"JAmiga" },
        { SA_Pens, (ULONG)pens },
        { SA_SharePens, TRUE },
        { SA_ErrorCode, (ULONG)error },
        { TAG_END, 0 }
    };
    return OpenScreenTagList(NULL, tags);
}

int main(void) {
    LONG args[2] = { 0, 0 }, result;
    struct RDArgs *rd;
    struct Screen *scr = NULL, *wb;
    ULONG error = 0;
    int depth, wanted, most, width = 640, height = 256;
    char before[MAXPUBSCREENNAME + 1];

    rd = ReadArgs((CONST_STRPTR)"FARBEN/N/A,BEFEHL/F/A", args, NULL);
    if(!rd) {
        PutStr((CONST_STRPTR)"Aufruf: Farben <Anzahl> <Befehl>, zum Beispiel: Farben 256 Bilder\n");
        return RETURN_ERROR;
    }
    for(wanted = 2; wanted < 8 && (1 << wanted) < *(LONG *)args[0]; wanted++);

    // As high as the Workbench: PAL or NTSC
    wb = LockPubScreen((CONST_STRPTR)"Workbench");
    if(wb) {
        LONG there = GetBitMapAttr(wb->RastPort.BitMap, BMA_DEPTH);
        if(wb->Height < height) height = wb->Height;
        UnlockPubScreen(NULL, wb);
        // It has enough colours itself (with a graphics card, for example)
        if(there >= wanted) {
            result = SystemTagList((CONST_STRPTR)args[1], NULL);
            if(result == -1) PutStr((CONST_STRPTR)"Farben: Der Befehl l\344\337t sich nicht starten.\n");
            FreeArgs(rd);
            return result == -1 ? RETURN_FAIL : result;
        }
    }

    // Chip memory may be short, too
    most = MaxDepth();
    for(depth = wanted < most ? wanted : most; depth >= 2 && error != OSERR_PUBNOTUNIQUE; depth--)
        if((scr = OpenPublic(depth, width, height, &error))) break;
    if(!scr) {
        PutStr((CONST_STRPTR)(error == OSERR_PUBNOTUNIQUE ? "Farben: Es l\344uft schon ein Programm mit eigenem Bildschirm.\n" :
                              "Farben: Der Bildschirm l\344\337t sich nicht \366ffnen.\n"));
        FreeArgs(rd);
        return RETURN_FAIL;
    }
    if(depth < wanted) {
        LONG values[2];
        values[0] = 1 << wanted;
        values[1] = 1 << depth;
        VPrintf((CONST_STRPTR)"Farben: %ld Farben gehen hier nicht (dazu geh\366ren die AGA-Chips des A1200\n"
                              "und genug Chip-RAM). Es sind jetzt %ld.\n", values);
        Flush(Output());
    }

    GetDefaultPubScreen((STRPTR)before);
    PubScreenStatus(scr, 0);
    SetDefaultPubScreen((CONST_STRPTR)NAME);
    result = SystemTagList((CONST_STRPTR)args[1], NULL);
    SetDefaultPubScreen(before[0] ? (CONST_STRPTR)before : NULL);

    // Somebody else may have a window there
    while(!(PubScreenStatus(scr, PSNF_PRIVATE) & 1) || !CloseScreen(scr)) {
        if(SetSignal(0, 0) & SIGBREAKF_CTRL_C) break;
        Delay(25);
    }
    if(result == -1) PutStr((CONST_STRPTR)"Farben: Der Befehl l\344\337t sich nicht starten.\n");
    FreeArgs(rd);
    return result == -1 ? RETURN_FAIL : result;
}
