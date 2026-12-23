/*
 * ChipRev.c - switches on what the graphics chips can do, as SetPatch does
 *
 * Belongs at the very start of the Startup-Sequence, before the first screen
 * opens. AROS starts with the old chips' features only and switches AGA on
 * when the first screen with more than 16 colours opens. Screens that were
 * there before, such as the Workbench, are distorted from then on.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <graphics/gfxbase.h>
#include <proto/exec.h>
#include <proto/graphics.h>

int main(void) {
    if(GfxBase->LibNode.lib_Version >= 39) SetChipRev(SETCHIPREV_BEST);
    return 0;
}
