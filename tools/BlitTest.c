/*
 * BlitTest.c - looks for errors of the blitter with transparent pictures
 *
 * Draws a small picture at each place within two words, in the four ways that
 * graphics.library offers, and reads the bitplanes with the processor. For
 * emulators and accelerators: all ways should print "ok".
 *
 * Usage: BlitTest
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <string.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/clip.h>
#include <graphics/layers.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/layers.h>

#define W 112
#define H 40
#define SIZE 28		/* the picture; its rows are 32 pixels long */
#define DEPTH 2

struct Library *LayersBase;

static UBYTE image[SIZE][SIZE];		/* its pens, 4: transparent */

static int Bit(PLANEPTR plane, int rowBytes, int x, int y) {
	return (((UBYTE *)plane)[y * rowBytes + (x >> 3)] >> (7 - (x & 7))) & 1;
}

int main(void) {
	static const char *names[] = { "BltMaskBitMapRastPort", "BltTemplate, one plane after the other", "BltBitMapRastPort (opaque)", "BltBitMapRastPort (or)" };
	struct Screen *scr = LockPubScreen(NULL);
	struct BitMap *bm = NULL, src;
	struct Layer_Info *info = NULL;
	struct Layer *layer = NULL;
	struct RastPort *rp;
	UBYTE *mem;
	int x, y, i, p, way, errors = 0;

	if(!scr) return 20;
	if(GetBitMapAttr(scr->RastPort.BitMap, BMA_DEPTH) > 8) {
		printf("This screen has no bitplanes, nothing to test\n");
		UnlockPubScreen(NULL, scr);
		return 0;
	}
	LayersBase = OpenLibrary((CONST_STRPTR)"layers.library", 36);
	mem = AllocMem(4 * SIZE * (DEPTH + 1), MEMF_CHIP | MEMF_CLEAR);
	bm = AllocBitMap(W, H, DEPTH, BMF_CLEAR, NULL);
	if(LayersBase) info = NewLayerInfo();
	if(bm && info) layer = CreateUpfrontLayer(info, bm, 0, 0, W - 1, H - 1, LAYERSIMPLE, NULL);
	if(!mem || !layer) {
		printf("Not enough memory\n");
		return 20;
	}
	rp = layer->rp;

	/* A ball with a rim, on a transparent background */
	InitBitMap(&src, DEPTH, 32, SIZE);
	for(p = 0; p < DEPTH; p++) src.Planes[p] = (PLANEPTR)(mem + 4 * SIZE * p);
	for(y = 0; y < SIZE; y++) for(x = 0; x < SIZE; x++) {
		int dx = 2 * x - SIZE + 1, dy = 2 * y - SIZE + 1, d = dx * dx + dy * dy, pen;
		pen = d > SIZE * SIZE ? 4 : d > (SIZE - 4) * (SIZE - 4) ? 1 : x < SIZE / 3 ? 2 : 3;
		image[y][x] = pen;
		for(p = 0; p <= DEPTH; p++)
			if(p < DEPTH ? (pen >> p) & 1 : pen != 4) mem[4 * SIZE * p + 4 * y + (x >> 3)] |= 0x80 >> (x & 7);
	}

	for(way = 0; way < 4; way++) {
		UBYTE *mask = mem + 4 * SIZE * DEPTH;
		int bad = 0;
		for(i = 0; i < 40; i++) {
			int wrong = 0, wx = 0, wy = 0, ww = 0, low = W, high = -1;
			SetRast(rp, 2);
			switch(way) {
				case 0:
					BltMaskBitMapRastPort(&src, 0, 0, rp, 16 + i, 6, SIZE, SIZE, 0xE0, (PLANEPTR)mask);
					break;
				case 1:
					SetDrMd(rp, JAM1);
					SetAPen(rp, 0);
					BltTemplate((PLANEPTR)mask, 0, 4, rp, 16 + i, 6, SIZE, SIZE);
					SetAPen(rp, 255);
					for(p = 0; p < DEPTH; p++) {
						rp->Mask = 1 << p;
						BltTemplate(src.Planes[p], 0, 4, rp, 16 + i, 6, SIZE, SIZE);
					}
					rp->Mask = 0xFF;
					break;
				default:
					BltBitMapRastPort(&src, 0, 0, rp, 16 + i, 6, SIZE, SIZE, way == 2 ? 0xC0 : 0xE0);
			}
			WaitBlit();
			for(y = 0; y < H; y++) for(x = 0; x < W; x++) {
				int sx = x - 16 - i, sy = y - 6, want = 2, have = 0;
				if(sx >= 0 && sx < SIZE && sy >= 0 && sy < SIZE) {
					int pen = image[sy][sx];
					want = way == 2 ? pen & 3 : way == 3 ? (pen & 3) | 2 : pen == 4 ? 2 : pen;
				}
				for(p = 0; p < DEPTH; p++) have |= Bit(bm->Planes[p], bm->BytesPerRow, x, y) << p;
				if(have != want) {
					if(!wrong++) {
						wx = x;
						wy = y;
						ww = have;
					}
					if(x < low) low = x;
					if(x > high) high = x;
				}
			}
			if(wrong && bad++ < 4)
				printf("  x %d: %d wrong pixels in columns %d to %d, first %d,%d has pen %d\n", 16 + i, wrong, low, high, wx, wy, ww);
		}
		printf("%s: %s", names[way], bad ? "ERROR" : "ok\n");
		if(bad) printf(" at %d of 40 places\n", bad);
		errors += bad;
	}
	DeleteLayer(0, layer);
	DisposeLayerInfo(info);
	FreeBitMap(bm);
	FreeMem(mem, 4 * SIZE * (DEPTH + 1));
	UnlockPubScreen(NULL, scr);
	CloseLibrary(LayersBase);
	return errors ? 5 : 0;
}
