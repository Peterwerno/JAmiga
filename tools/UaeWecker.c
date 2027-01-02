/*
 * UaeWecker.c - keeps hard disk files of FS-UAE from standing still
 *
 *   UaeWecker
 *
 * For hard disk images that are made for emulators, in the
 * Startup-Sequence. FS-UAE (3.1.66 and 3.2.35, src/native2amiga.cpp) reads
 * hard disk files (uaehf.device) in a thread of its own and tells the Amiga
 * with an interrupt that a request is ready. It changes the variable for that,
 * uae_int_requested, in several threads without a lock. When the emulated
 * machine sets other interrupts at the same moment, which happens most while
 * sound is playing, the interrupt is lost, and the file system waits for the
 * reply for ever. The reply itself is still there: with the next interrupt of
 * this kind all of them arrive.
 *
 * So this program sends a request to uaehf.device twenty times each second that
 * does nothing. TD_REMCHANGEINT is answered without the other thread, thus
 * its interrupt is hardly ever lost. If it is, the next of REQUESTS requests brings
 * that one back, too. Without uaehf.device, on a real Amiga and in
 * other emulators, it ends at once.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <devices/timer.h>
#include <devices/trackdisk.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>

#include <proto/exec.h>
#include <proto/dos.h>

#define PAUSE		50000	/* microseconds */
#define PRIORITY	11	/* above the file system, so that a busy program does not stop it */
#define UNITS		8
#define REQUESTS	4	/* taken in turn */

static struct IOStdReq *disk, requests[REQUESTS];
static struct timerequest *timer;
static struct Task *starter;
static LONG ok;

/* SendIO() without a change of the flags */
static void Begin(struct IORequest *io) {
	register struct IORequest *a1 __asm("a1") = io;
	register struct Device *a6 __asm("a6") = io->io_Device;

	__asm__ volatile("jsr -30(%%a6)" : "+r"(a1) : "r"(a6) : "d0", "d1", "a0", "cc", "memory");
}

/* Opens the devices here, because the ports belong to this process */
static LONG OpenAll(void) {
	struct MsgPort *diskPort = CreateMsgPort(), *timerPort = CreateMsgPort();
	LONG unit;

	disk = (struct IOStdReq *)CreateIORequest(diskPort, sizeof(*disk));
	timer = (struct timerequest *)CreateIORequest(timerPort, sizeof(*timer));
	if(disk && timer && !OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)timer, 0)) {
		for(unit = 0; unit < UNITS; unit++)
			if(!OpenDevice((STRPTR)"uaehf.device", unit, (struct IORequest *)disk, 0)) return 1;
		CloseDevice((struct IORequest *)timer);
	}
	DeleteIORequest((struct IORequest *)timer);
	DeleteIORequest((struct IORequest *)disk);
	DeleteMsgPort(timerPort);
	DeleteMsgPort(diskPort);
	return 0;
}

static void Process(void) {
	LONG i;

	ok = OpenAll();
	Forbid();
	Signal(starter, SIGF_SINGLE);
	// (the starter unloads the program after this, if it was no use)
	if(!ok) return;
	Permit();
	for(i = 0; i < REQUESTS; i++) requests[i] = *disk;
	for(i = 0;; i = (i + 1) % REQUESTS) {
		struct IORequest *io = (struct IORequest *)&requests[i];

		timer->tr_node.io_Command = TR_ADDREQUEST;
		timer->tr_time.tv_secs = 0;
		timer->tr_time.tv_micro = PAUSE;
		DoIO((struct IORequest *)timer);
		if(requests[i].io_Command) {
			// (on its way for the whole round: nothing answers at the moment)
			if(!CheckIO(io)) continue;
			WaitIO(io);
		}
		requests[i].io_Command = TD_REMCHANGEINT;
		requests[i].io_Flags = 0;
		Begin(io);
	}
}

int main(void) {
	struct CommandLineInterface *cli = Cli();

	if(!cli) return RETURN_FAIL;
	starter = FindTask(NULL);
	SetSignal(0, SIGF_SINGLE);
	if(!CreateNewProcTags(NP_Entry, (ULONG)Process, NP_Name, (ULONG)"UaeWecker",
	                      NP_Priority, PRIORITY, NP_StackSize, 4096, TAG_END)) return RETURN_FAIL;
	Wait(SIGF_SINGLE);
	// The process goes on in this program: the shell must not unload it
	if(ok) cli->cli_Module = 0;
	return RETURN_OK;
}
