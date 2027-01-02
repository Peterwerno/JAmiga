/*
 * File:    java-sound/de_jamiga_sound_MidiPort.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */


/*
 * The native methods of de.jamiga.sound.MidiPort, see midiport.h
 */

#include "config.h"

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <exec/semaphores.h>
#include <devices/serial.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <hardware/cia.h>
#include <hardware/custom.h>
#include <hardware/intbits.h>
#include <resources/misc.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/misc.h>
#include <proto/timer.h>

#include "de_jamiga_sound_MidiPort.h"
#include "de_jamiga_sound_Audio.h"
#include "soundserver.h"
#include "midiport.h"

/* opened by the library */
extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#undef CUSTOM
#define CUSTOM		((volatile struct Custom *)0xDFF000)
#define CIAB_PRA	(*(volatile UBYTE *)0xBFD000)
#define CIAB_DDRA	(*(volatile UBYTE *)0xBFD200)
#define LINES		(CIAF_COMDTR | CIAF_COMRTS)
#define ADKF_BREAK	0x0800		/* the line is held low */

#define SERDATR_STOP	0x0100		/* with 8 data bits */
#define EXCLUSIVE	32		/* bytes of such a message until the reader wakes up */
#define BAUD		31250
#define BYTE_MICROS	320		/* 10 bits */
#define IN_SIZE		1024		/* bytes, a power of two: a third of a second */
#define OUT_SIZE	1024
#define DEVICE_BUFFER	4096
#define NAME_SIZE	64
#define DEVICE_STACK	8192

struct Received {
	ULONG	time;		/* E clock */
	UWORD	data;		/* with MIDIF_LOST */
};

/* There is only one port; Java sees to it that open() and close() do not
   meet, and that only one thread reads and one writes */
struct Port {
	APTR		owner;		/* the VM, or NULL: closed */
	volatile LONG	users;		/* threads in read() and write() */
	volatile LONG	closing;
	volatile LONG	cancelled;	/* the thread that reads has to stop */
	LONG		hardware;	/* else it is a device */

	struct timerequest timer;	/* for the E clock */

	struct Interrupt receive, send;
	struct Interrupt *oldReceive, *oldSend;
	UWORD		oldEnabled;
	UBYTE		oldLines, oldDirections;

	struct Received	*in;
	volatile ULONG	inWrite, inRead;	/* count on and on */
	UBYTE		*out;
	volatile ULONG	outWrite, outRead;
	volatile UBYTE	sending;
	volatile UBYTE	lost;
	volatile UBYTE	complete;	/* at least one message is there */
	UBYTE		stopBits;	/* they are told, see Receive() */
	UWORD		zeros;		/* without a stop bit, one after the other */
	UBYTE		need, got;	/* data bytes of the message that comes in */
	struct Task	*reader, *writer;	/* wait for a signal */
	ULONG		readerSignal, writerSignal;

	struct IOExtSer	serial;		/* the device, to be copied */
	STRPTR		device;
	LONG		unit;
	LONG		result;		/* of OpenSerial() */
	struct Task	*process;	/* see DeviceProcess() */
	struct Task	*caller;	/* waits for it */
	volatile LONG	state;
};

static struct SignalSemaphore lock;	/* for owner, between programs */
static struct Port port;
#ifdef JA_NATIVE_PPC
#define TimerBase midiTimerBase	/* (all in one program) */
#endif
static struct Device *TimerBase;
#ifndef JA_NATIVE_PPC
static struct Library *MiscBase;
static const char name[] = "JAmiga MIDI";
#endif

void MidiInit(void) {
	InitSemaphore(&lock);
	port.owner = NULL;
}

/* The port of an Amiga itself. The machines of AmigaOS 4 and MorphOS have
   others, so there it is always a device */
#ifndef JA_NATIVE_PPC

/* --- the interrupts --- */

/* Data bytes after a status byte; a system exclusive message is told in
   pieces */
static UBYTE Needs(UBYTE status) {
	if(status < 0xF0) return (status & 0xE0) == 0xC0 ? 1 : 2;
	if(status == 0xF0) return EXCLUSIVE;
	if(status == 0xF2) return 2;
	return status == 0xF1 || status == 0xF3 ? 1 : 0;
}

/* A byte has come: 320 microseconds until the next one */
static void Receive(void) {
	UWORD word = CUSTOM->serdatr;
	struct Received *r;
	struct EClockVal now;
	UBYTE data = word, done;

	// (this clears the overrun bit, too)
	CUSTOM->intreq = INTF_RBF;
	// A line that is held low (no power at the other end, or the loopback
	// cable of vAmiga) looks like zeros without an end. They have no stop bit;
	// but there are emulators that never tell one, or only with a status byte
	if((word & SERDATR_STOP) || data) {
		if((word & SERDATR_STOP) && data && data < 0x80) port.stopBits = 1;
		port.zeros = 0;
	}
	else if(port.stopBits || ++port.zeros > (port.need == EXCLUSIVE ? 1024 : 3)) {
		port.need = 0;
		port.lost = 1;
		return;
	}
	if(word & 0x8000) port.lost = 1;
	// The rest of a message without its beginning: nobody would take it out of
	// the buffer
	if(data < 0x80 && !port.need) return;
	ReadEClock(&now);
	if(port.inWrite - port.inRead >= IN_SIZE) {
		port.lost = 1;
		return;
	}
	r = &port.in[port.inWrite & (IN_SIZE - 1)];
	r->time = now.ev_lo;
	r->data = port.lost ? data | MIDIF_LOST : data;
	port.lost = 0;
	port.inWrite++;

	// The reader wakes up for whole messages only
	if(data >= 0xF8) done = 1;
	else if(data & 0x80) {
		port.need = Needs(data);
		port.got = 0;
		done = !port.need;
	}
	else {
		done = port.need && ++port.got >= port.need;
		if(done) port.got = 0;
	}
	if(!done) return;
	port.complete = 1;
	if(port.reader) Signal(port.reader, port.readerSignal);
}

/* There is room for the next byte */
static void SendNext(void) {
	CUSTOM->intreq = INTF_TBE;
	if(port.outRead != port.outWrite) {
		CUSTOM->serdat = 0x100 | port.out[port.outRead & (OUT_SIZE - 1)];
		port.outRead++;
	}
	else {
		CUSTOM->intena = INTF_TBE;
		port.sending = 0;
	}
	// (not for each byte)
	if(port.writer && port.outWrite - port.outRead <= OUT_SIZE / 2) Signal(port.writer, port.writerSignal);
}

/* --- open and close --- */

/* Returns who has the port, or NULL: now it is ours */
static UBYTE *TakeMisc(ULONG unit) {
	UBYTE *other = AllocMiscResource(unit, (STRPTR)name);
	struct Library *device;

	if(!other) return NULL;
	// serial.device keeps the port after it was closed until it is removed
	Forbid();
	device = (struct Library *)FindName(&SysBase->DeviceList, (STRPTR)SERIALNAME);
	if(device && !device->lib_OpenCnt) RemDevice((struct Device *)device);
	Permit();
	return AllocMiscResource(unit, (STRPTR)name);
}

static LONG OpenHardware(void) {
	ULONG clock = SysBase->ex_EClockFrequency * 5;

	if(!clock) clock = 3546895;
	MiscBase = OpenResource((STRPTR)MISCNAME);
	if(!MiscBase) return SOUND_ERROR_DEVICE;
	port.in = AllocVec(IN_SIZE * sizeof(struct Received), MEMF_PUBLIC);
	port.out = AllocVec(OUT_SIZE, MEMF_PUBLIC);
	if(!port.in || !port.out) return SOUND_ERROR_MEMORY;
	if(TakeMisc(MR_SERIALPORT)) return MIDI_ERROR_BUSY;
	if(TakeMisc(MR_SERIALBITS)) {
		FreeMiscResource(MR_SERIALPORT);
		return MIDI_ERROR_BUSY;
	}
	port.receive.is_Node.ln_Type = port.send.is_Node.ln_Type = NT_INTERRUPT;
	port.receive.is_Node.ln_Name = port.send.is_Node.ln_Name = (char *)name;
	port.receive.is_Code = (void (*)())Receive;
	port.send.is_Code = (void (*)())SendNext;

	Disable();
	port.oldEnabled = CUSTOM->intenar & (INTF_RBF | INTF_TBE);
	CUSTOM->intena = INTF_RBF | INTF_TBE;
	port.oldReceive = SetIntVector(INTB_RBF, &port.receive);
	port.oldSend = SetIntVector(INTB_TBE, &port.send);
	// Some interfaces take their power from these lines
	port.oldLines = CIAB_PRA & LINES;
	port.oldDirections = CIAB_DDRA & LINES;
	CIAB_DDRA |= LINES;
	CIAB_PRA &= ~LINES;
	CUSTOM->adkcon = ADKF_BREAK;
	CUSTOM->serper = (clock + BAUD / 2) / BAUD - 1;
	(void)CUSTOM->serdatr;
	CUSTOM->intreq = INTF_RBF | INTF_TBE;
	CUSTOM->intena = INTF_SETCLR | INTF_RBF;
	Enable();
	port.hardware = 1;
	return 0;
}

static void CloseHardware(void) {
	Disable();
	CUSTOM->intena = INTF_RBF | INTF_TBE;
	CUSTOM->intreq = INTF_RBF | INTF_TBE;
	SetIntVector(INTB_RBF, port.oldReceive);
	SetIntVector(INTB_TBE, port.oldSend);
	CIAB_PRA = (CIAB_PRA & ~LINES) | port.oldLines;
	CIAB_DDRA = (CIAB_DDRA & ~LINES) | port.oldDirections;
	if(port.oldEnabled) CUSTOM->intena = INTF_SETCLR | port.oldEnabled;
	Enable();
	FreeMiscResource(MR_SERIALBITS);
	FreeMiscResource(MR_SERIALPORT);
}

#endif /* JA_NATIVE_PPC */

static void Clear(void *data, LONG size) {
	UBYTE *p = data;

	while(size-- > 0) *p++ = 0;
}

static void InitPort(struct MsgPort *p, LONG bit) {
	p->mp_Node.ln_Type = NT_MSGPORT;
	p->mp_Node.ln_Name = NULL;
	p->mp_Node.ln_Pri = 0;
	p->mp_Flags = PA_SIGNAL;
	p->mp_SigBit = bit;
	p->mp_SigTask = FindTask(NULL);
	p->mp_MsgList.lh_Head = (struct Node *)&p->mp_MsgList.lh_Tail;
	p->mp_MsgList.lh_Tail = NULL;
	p->mp_MsgList.lh_TailPred = (struct Node *)&p->mp_MsgList.lh_Head;
}

static LONG OpenSerial(STRPTR device, LONG unit) {
	struct IOExtSer *io = &port.serial;
	struct MsgPort *reply = CreateMsgPort();
	LONG result = 0;

	if(!reply) return SOUND_ERROR_MEMORY;
	io->IOSer.io_Message.mn_ReplyPort = reply;
	io->IOSer.io_Message.mn_Length = sizeof(*io);
	io->io_SerFlags = SERF_XDISABLED | SERF_RAD_BOOGIE;
	if(OpenDevice(device, unit, (struct IORequest *)io, 0))
		result = io->IOSer.io_Error == SerErr_DevBusy ? MIDI_ERROR_BUSY : SOUND_ERROR_DEVICE;
	else {
		io->io_RBufLen = DEVICE_BUFFER;
		io->io_Baud = BAUD;
		io->io_ReadLen = io->io_WriteLen = 8;
		io->io_StopBits = 1;
		io->io_ExtFlags = 0;
		io->io_SerFlags = SERF_XDISABLED | SERF_RAD_BOOGIE;
		io->IOSer.io_Command = SDCMD_SETPARAMS;
		if(DoIO((struct IORequest *)io)) {
			CloseDevice((struct IORequest *)io);
			result = SOUND_ERROR_FORMAT;
		}
	}
	io->IOSer.io_Message.mn_ReplyPort = NULL;
	DeleteMsgPort(reply);
	return result;
}

/* States of the process */
#define DEVICE_OPENS	0
#define DEVICE_OPEN	1		/* or not, see result */
#define DEVICE_CLOSES	2
#define DEVICE_CLOSED	3

/* The caller may be waiting for a semaphore with the same signal at other
   times, so the state counts */
static void WaitState(LONG state) {
	while(port.state < state) Wait(SIGF_SINGLE);
}

/* The thread that opens the port is often not the one that closes it, and it
   may have ended by then. The serial.device of AmigaOS 4.1 never comes back
   from CloseDevice() in that case. So a process does both */
static void DeviceProcess(void) {
	LONG result = OpenSerial(port.device, port.unit);

	Forbid();
	port.process = FindTask(NULL);
	port.result = result;
	port.state = DEVICE_OPEN;
	Signal(port.caller, SIGF_SINGLE);
	if(result < 0) return;		// (the end of the process is Permit(), too)
	Permit();

	WaitState(DEVICE_CLOSES);
	CloseDevice((struct IORequest *)&port.serial);
	Forbid();
	port.state = DEVICE_CLOSED;
	Signal(port.caller, SIGF_SINGLE);
}

static LONG StartDevice(STRPTR device, LONG unit) {
	port.device = device;
	port.unit = unit;
	port.caller = FindTask(NULL);
	port.state = DEVICE_OPENS;
	if(!CreateNewProcTags(JA_NP_NATIVE NP_Entry, (ULONG)DeviceProcess, JA_NP_STACK(DEVICE_STACK),
	                      NP_Name, (ULONG)"JAmiga MIDI", TAG_END)) return SOUND_ERROR_MEMORY;
	WaitState(DEVICE_OPEN);
	return port.result;
}

static void StopDevice(void) {
	port.caller = FindTask(NULL);
	Forbid();
	port.state = DEVICE_CLOSES;
	Signal(port.process, SIGF_SINGLE);
	Permit();
	WaitState(DEVICE_CLOSED);
}

static void FreeAll(void) {
	if(port.timer.tr_node.io_Device) CloseDevice((struct IORequest *)&port.timer);
	FreeVec(port.in);
	FreeVec(port.out);
	port.in = NULL;
	port.out = NULL;
	port.owner = NULL;
}

/* device: its name, or NULL: the serial port of this machine */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_MidiPort_open(JNIEnv *env, jclass clazz, jbyteArray device, jint unit) {
	char text[NAME_SIZE];
	LONG result, length;
	jbyte *from;

	text[0] = 0;
	if(device) {
		length = (*env)->GetArrayLength(env, device);
		if(length >= NAME_SIZE) return SOUND_ERROR_DEVICE;
		from = (*env)->GetByteArrayElements(env, device, NULL);
		if(!from) return SOUND_ERROR_MEMORY;
		CopyMem(from, text, length);
		text[length] = 0;
		(*env)->ReleaseByteArrayElements(env, device, from, 0);
	}
	ObtainSemaphore(&lock);
	if(port.owner) result = MIDI_ERROR_BUSY;
	else {
		Clear(&port, sizeof(port));
		port.owner = Owner((JavaVM *)(*env)->reserved0);
		if(OpenDevice((STRPTR)TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&port.timer, 0)) {
			port.timer.tr_node.io_Device = NULL;
			result = SOUND_ERROR_DEVICE;
		}
		else {
			TimerBase = port.timer.tr_node.io_Device;
			if(text[0]) result = StartDevice((STRPTR)text, unit);
#ifdef JA_NATIVE_PPC
			else result = StartDevice((STRPTR)SERIALNAME, 0);
#else
			else if(SoundFine()) result = StartDevice((STRPTR)SERIALNAME, 0);
			else result = OpenHardware();
#endif
		}
		if(result < 0) FreeAll();
	}
	ReleaseSemaphore(&lock);
	return result;
}

/* Threads that wait have to come back */
static void WakeAll(void) {
	port.closing = 1;
	Disable();
	if(port.reader) Signal(port.reader, port.readerSignal);
	if(port.writer) Signal(port.writer, port.writerSignal);
	Enable();
}

/* What was written before is still sent. With the semaphore */
static void ClosePort(void) {
#ifndef JA_NATIVE_PPC
	LONG i;
#endif

	WakeAll();
	while(port.users > 0) Delay(1);
#ifndef JA_NATIVE_PPC
	if(port.hardware) {
		// (at most a third of a second)
		for(i = 0; port.sending && i < 25; i++) Delay(1);
		// The last byte is still on its way
		Delay(1);
		CloseHardware();
	}
	else
#endif
	StopDevice();
	FreeAll();
}

JNIEXPORT void JNICALL Java_de_jamiga_sound_MidiPort_close(JNIEnv *env, jclass clazz) {
	ObtainSemaphore(&lock);
	if(port.owner == Owner((JavaVM *)(*env)->reserved0)) ClosePort();
	ReleaseSemaphore(&lock);
}

/* A program ends; its threads are gone, perhaps in the middle of read() */
void ForgetMidi(APTR owner) {
	LONG i;

	ObtainSemaphore(&lock);
	if(port.owner && port.owner == owner) {
		WakeAll();
		for(i = 0; port.users > 0 && i < 10; i++) Delay(1);
		port.reader = port.writer = NULL;
		port.users = 0;
		ClosePort();
	}
	ReleaseSemaphore(&lock);
}

/* --- reading and writing --- */

static LONG Enter(void) {
	LONG ok;

	Forbid();
	ok = port.owner && !port.closing;
	if(ok) port.users++;
	Permit();
	return ok;
}

static void Leave(void) {
	Forbid();
	port.users--;
	Permit();
}

static void Poll(JNIEnv *env) {
	void (*poll)(JNIEnv *) = (void (*)(JNIEnv *))(*env)->reserved2;

	if(poll) poll(env);
}

/* Sends a request to the device and waits. Returns the signals: with CTRL-E or
   if the port is closed it was cut short */
static ULONG Transfer(struct IOExtSer *io, struct Task **who, ULONG *signal, LONG bit) {
	ULONG signals = 0;

	SendIO((struct IORequest *)io);
	*signal = 1L << bit;
	*who = FindTask(NULL);
	while(!CheckIO((struct IORequest *)io)) {
		signals |= Wait((1L << bit) | SIGBREAKF_CTRL_E);
		if((signals & SIGBREAKF_CTRL_E) || port.closing || (port.cancelled && who == &port.reader)) {
			// (what has come until now counts)
			AbortIO((struct IORequest *)io);
			break;
		}
	}
	*who = NULL;
	WaitIO((struct IORequest *)io);
	return signals;
}

static LONG ReadSerial(jint *to, LONG room, LONG bit, ULONG *signals) {
	struct IOExtSer io = port.serial;
	struct MsgPort reply;
	struct EClockVal now;
	UBYTE buffer[128];
	ULONG each, more;
	LONG i, n;

	InitPort(&reply, bit);
	io.IOSer.io_Message.mn_ReplyPort = &reply;
	io.IOSer.io_Command = CMD_READ;
	io.IOSer.io_Flags = 0;
	io.IOSer.io_Data = buffer;
	io.IOSer.io_Length = 1;
	*signals = Transfer(&io, &port.reader, &port.readerSignal, bit);
	n = io.IOSer.io_Actual;
	if(n < 1) {
		// (an error at once must not become a busy loop)
		if(io.IOSer.io_Error && !(*signals & SIGBREAKF_CTRL_E) && !port.closing && !port.cancelled) Delay(1);
		return 0;
	}
	each = ReadEClock(&now) * 8 / 25000;	// BYTE_MICROS
	// What has come since then
	io.IOSer.io_Command = SDCMD_QUERY;
	if(!DoIO((struct IORequest *)&io) && (more = io.IOSer.io_Actual) > 0) {
		if(more > sizeof(buffer) - 1) more = sizeof(buffer) - 1;
		if(more > (ULONG)room - 1) more = room - 1;
		io.IOSer.io_Command = CMD_READ;
		io.IOSer.io_Data = buffer + 1;
		io.IOSer.io_Length = more;
		DoIO((struct IORequest *)&io);
		n += io.IOSer.io_Actual;
	}
	for(i = 0; i < n; i++) {
		*to++ = now.ev_lo - (n - 1 - i) * each;
		*to++ = buffer[i];
	}
	return n;
}

static LONG ReadHardware(jint *to, LONG room, LONG bit, ULONG *signals) {
	LONG n;

	Disable();
	port.readerSignal = 1L << bit;
	port.reader = FindTask(NULL);
	Enable();
	while(!port.complete && !port.closing && !port.cancelled && !(*signals & SIGBREAKF_CTRL_E))
		*signals |= Wait((1L << bit) | SIGBREAKF_CTRL_E);
	Disable();
	port.reader = NULL;
	port.complete = 0;
	n = port.inWrite - port.inRead;
	if(n > room) {
		n = room;
		port.complete = 1;
	}
	Enable();
	for(room = n; room > 0; room--) {
		struct Received *r = &port.in[port.inRead & (IN_SIZE - 1)];
		*to++ = r->time;
		*to++ = r->data;
		port.inRead++;
	}
	return n;
}

/**
 * Waits for messages.
 *
 * @param data gets the E clock of now (two numbers), then the time and the
 *        byte for each one
 * @return bytes, or an error; SOUND_ERROR_STOPPED also after an interrupt
 */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_MidiPort_read(JNIEnv *env, jclass clazz, jintArray data) {
	struct EClockVal now;
	jint buffer[2 * 64];
	LONG bit, n;
	ULONG signals;
	jint *to;

	for(;;) {
		if(!Enter()) return SOUND_ERROR_CLOSED;
		if(port.cancelled) {
			port.cancelled = 0;
			Leave();
			return SOUND_ERROR_STOPPED;
		}
		bit = AllocSignal(-1);
		if(bit < 0) {
			Leave();
			return SOUND_ERROR_MEMORY;
		}
		signals = 0;
		n = port.hardware ? ReadHardware(buffer, 64, bit, &signals) : ReadSerial(buffer, 64, bit, &signals);
		if(n > 0) ReadEClock(&now);
		FreeSignal(bit);
		Leave();
		// (the thread may end here)
		if(signals & SIGBREAKF_CTRL_E) Poll(env);
		if(n > 0) break;
		if(signals & SIGBREAKF_CTRL_E) {
			// For the sleep() that comes next, see MidiInput.run()
			Signal(FindTask(NULL), SIGBREAKF_CTRL_E);
			return SOUND_ERROR_STOPPED;
		}
	}
	to = (*env)->GetIntArrayElements(env, data, NULL);
	if(!to) return SOUND_ERROR_MEMORY;
	to[0] = now.ev_hi;
	to[1] = now.ev_lo;
	CopyMem(buffer, to + 2, n * 2 * sizeof(jint));
	(*env)->ReleaseIntArrayElements(env, data, to, 0);
	return n;
}

static LONG WriteSerial(UBYTE *from, LONG length, LONG bit, ULONG *signals) {
	struct IOExtSer io = port.serial;
	struct MsgPort reply;

	InitPort(&reply, bit);
	io.IOSer.io_Message.mn_ReplyPort = &reply;
	io.IOSer.io_Command = CMD_WRITE;
	io.IOSer.io_Flags = 0;
	io.IOSer.io_Data = from;
	io.IOSer.io_Length = length;
	*signals = Transfer(&io, &port.writer, &port.writerSignal, bit);
	return io.IOSer.io_Actual;
}

static LONG WriteHardware(UBYTE *from, LONG length, LONG bit, ULONG *signals) {
	LONG i, n;

	if(port.outWrite - port.outRead >= OUT_SIZE) {
		Disable();
		port.writerSignal = 1L << bit;
		port.writer = FindTask(NULL);
		Enable();
		while(port.outWrite - port.outRead >= OUT_SIZE && !port.closing && !(*signals & SIGBREAKF_CTRL_E))
			*signals |= Wait((1L << bit) | SIGBREAKF_CTRL_E);
		Disable();
		port.writer = NULL;
		Enable();
	}
	n = OUT_SIZE - (port.outWrite - port.outRead);
	if(n > length) n = length;
	for(i = 0; i < n; i++) port.out[(port.outWrite + i) & (OUT_SIZE - 1)] = from[i];
	Disable();
	port.outWrite += n;
	if(n > 0 && !port.sending) {
		port.sending = 1;
		CUSTOM->intena = INTF_SETCLR | INTF_TBE;
		CUSTOM->intreq = INTF_SETCLR | INTF_TBE;
	}
	Enable();
	return n;
}

/* Returns how many bytes were taken, which may be fewer, or an error */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_MidiPort_write(JNIEnv *env, jclass clazz, jbyteArray data, jint offset, jint length) {
	UBYTE buffer[128];
	ULONG signals = 0;
	jbyte *from;
	LONG bit, n;

	if(length > (LONG)sizeof(buffer)) length = sizeof(buffer);
	from = (*env)->GetByteArrayElements(env, data, NULL);
	if(!from) return SOUND_ERROR_MEMORY;
	CopyMem(from + offset, buffer, length);
	(*env)->ReleaseByteArrayElements(env, data, from, 0);
	if(!Enter()) return SOUND_ERROR_CLOSED;
	bit = AllocSignal(-1);
	if(bit < 0) {
		Leave();
		return SOUND_ERROR_MEMORY;
	}
	n = port.hardware ? WriteHardware(buffer, length, bit, &signals) : WriteSerial(buffer, length, bit, &signals);
	FreeSignal(bit);
	Leave();
	if(signals & SIGBREAKF_CTRL_E) Poll(env);
	return n;
}

/* The thread in read() comes back, or the next one that calls it */
JNIEXPORT void JNICALL Java_de_jamiga_sound_MidiPort_cancel(JNIEnv *env, jclass clazz) {
	port.cancelled = 1;
	Disable();
	if(port.reader) Signal(port.reader, port.readerSignal);
	Enable();
}

/* --- time --- */

/* The port must be open for these two */
JNIEXPORT jint JNICALL Java_de_jamiga_sound_MidiPort_frequency(JNIEnv *env, jclass clazz) {
	struct EClockVal now;

	return ReadEClock(&now);
}

JNIEXPORT void JNICALL Java_de_jamiga_sound_MidiPort_now(JNIEnv *env, jclass clazz, jintArray clock) {
	struct EClockVal now;
	jint *to = (*env)->GetIntArrayElements(env, clock, NULL);

	if(!to) return;
	ReadEClock(&now);
	to[0] = now.ev_hi;
	to[1] = now.ev_lo;
	(*env)->ReleaseIntArrayElements(env, clock, to, 0);
}
