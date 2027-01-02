/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * The Amiga side of ci/os4run: as much of exec.library, dos.library,
 * utility.library and timer.device as JAmiga needs. Windows are in windows.c; no sound. */
#include <exec/exec.h>
#include <exec/execbase.h>
#include <exec/interfaces.h>
#include <exec/exectags.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/var.h>
#include <utility/utility.h>
#include <utility/date.h>
#include <interfaces/exec.h>
#include <interfaces/dos.h>
#include <interfaces/utility.h>
#include <interfaces/timer.h>
#include <libraries/bsdsocket.h>
#include <interfaces/bsdsocket.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/classes.h>
#include <graphics/gfxbase.h>
#include <libraries/gadtools.h>
#include <devices/inputevent.h>
#include <devices/clipboard.h>
#include <interfaces/intuition.h>
#include <interfaces/graphics.h>
#include <interfaces/layers.h>
#include <interfaces/gadtools.h>
#include <interfaces/keymap.h>
#include <interfaces/cybergraphics.h>
#include <interfaces/wb.h>
#include <devices/input.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/ioctl.h>
#include <stdarg.h>
#include <string.h>
#include "emu.h"

#define AMIGA_EPOCH	252460800U	/* 1978 */
#define DAY		86400U

/* --- tasks --- */

enum { READY, WAIT_SIGNAL, WAIT_SEMAPHORE, SLEEP };

struct Proc {
	struct Process pr;	/* first */
	struct Proc *next;
	void *context;
	void *stack;
	unsigned int stackSize;
	int nest;		/* Forbid() of this task */
	int state;
	struct SignalSemaphore *semaphore;	/* WAIT_SEMAPHORE for it since "order" */
	unsigned int order;
	int shared;
	unsigned int seconds, micro;	/* SLEEP until */
	unsigned int turn;	/* READY: the lowest one is the next of its priority */
	int (*entry)(char *, int, void *);
	char *args;
	int closeInput, closeOutput;
	char name[64];
	char program[256];
};

static struct Proc *procs, *current, *dead;
static volatile int nest, pending;
static unsigned int turns;
static struct ExecBase execBase;
static struct Proc *firstProc;	/* the first process */
static struct List timers;	/* struct TimeRequest */
static struct List ports;
static unsigned int memoryLimit = 128 << 20;
static int debug;

#define SET(i, prefix, name) i.name = (void *)prefix##_##name

static VARARGS68K void Message(const char *format, ...) {
	char text[1024];
	va_list args;
	int n;

	va_startlinear(args, format);
	n = HostFormat(text, sizeof(text), format, va_getlinearva(args, void *));
	va_end(args);
	HostWrite(2, text, n < sizeof(text) ? n : sizeof(text) - 1);
}

static void List_New(struct List *list) {
	list->lh_Head = (struct Node *)&list->lh_Tail;
	list->lh_Tail = NULL;
	list->lh_TailPred = (struct Node *)&list->lh_Head;
}

static void List_AddTail(struct List *list, struct Node *node) {
	node->ln_Succ = (struct Node *)&list->lh_Tail;
	node->ln_Pred = list->lh_TailPred;
	list->lh_TailPred->ln_Succ = node;
	list->lh_TailPred = node;
}

static void List_Remove(struct Node *node) {
	node->ln_Pred->ln_Succ = node->ln_Succ;
	node->ln_Succ->ln_Pred = node->ln_Pred;
}

static struct Node *List_RemHead(struct List *list) {
	struct Node *node = list->lh_Head;

	if(!node->ln_Succ) return NULL;
	List_Remove(node);
	return node;
}

/* As in exec only a task of a higher priority runs at once, the others at the
   next tick or when this one waits */
static void MakeReady(struct Proc *p) {
	if(!current || p->pr.pr_Task.tc_Node.ln_Pri > current->pr.pr_Task.tc_Node.ln_Pri) pending = 1;
	p->state = READY;
	p->turn = ++turns;
	p->pr.pr_Task.tc_State = TS_READY;
}

static void DoSignal(struct Proc *p, ULONG signals) {
	p->pr.pr_Task.tc_SigRecvd |= signals;
	if(p->state == WAIT_SIGNAL && (p->pr.pr_Task.tc_SigRecvd & p->pr.pr_Task.tc_SigWait)) MakeReady(p);
}

static void DoPut(struct MsgPort *port, struct Message *message, int type) {
	message->mn_Node.ln_Type = type;
	List_AddTail(&port->mp_MsgList, &message->mn_Node);
	if((port->mp_Flags & PF_ACTION) == PA_SIGNAL && port->mp_SigTask) DoSignal(port->mp_SigTask, 1UL << port->mp_SigBit);
}

static int Later(unsigned int s1, unsigned int m1, unsigned int s2, unsigned int m2) {
	return s1 != s2 ? s1 > s2 : m1 > m2;
}

/* Wakes what waits for the time; the microseconds until the next one does, or
   -1 if there is none */
static int CheckTimers(void) {
	struct Node *node, *next;
	struct Proc *p;
	unsigned int s, m;
	int wait = -1;

	HostClock(&s, &m);
#define DUE(ds, dm) (!Later(ds, dm, s, m))
#define LEFT(ds, dm) { int left = (ds) - s > 1000 ? 1000000000 : ((ds) - s) * 1000000 + (int)(dm) - (int)m; if(wait < 0 || left < wait) wait = left; }
	for(node = timers.lh_Head; (next = node->ln_Succ); node = next) {
		struct TimeRequest *t = (struct TimeRequest *)node;

		if(DUE(t->Time.Seconds, t->Time.Microseconds)) {
			List_Remove(node);
			t->Request.io_Error = 0;
			t->Time.Seconds = t->Time.Microseconds = 0;
			DoPut(t->Request.io_Message.mn_ReplyPort, &t->Request.io_Message, NT_REPLYMSG);
		}
		else LEFT(t->Time.Seconds, t->Time.Microseconds)
	}
	for(p = procs; p; p = p->next) if(p->state == SLEEP) {
		if(DUE(p->seconds, p->micro)) MakeReady(p);
		else LEFT(p->seconds, p->micro)
	}
	return wait;
}

void SystemTasks(void) {
	static const char *const states[] = { "ready", "Wait()", "ObtainSemaphore()", "sleeps" };
	struct Proc *p;

	for(p = procs; p; p = p->next) {
		Message("%s%s: %s, priority %ld, signals %08lx of %08lx, semaphore %p, called from", p == current ? "* " : "  ", p->name, states[p->state],
			(long)p->pr.pr_Task.tc_Node.ln_Pri, p->pr.pr_Task.tc_SigRecvd, p->pr.pr_Task.tc_SigWait, p->semaphore);
		HostTrace(p == current ? __builtin_frame_address(0) : (void *)HostRegisters(p->context)[1]);
	}
}

/* (nest is at least 1 here, and it is again when the task goes on) */
static void Reschedule(void) {
	struct Proc *p, *best, *old = current;
	int wait;

	if(old->state == READY) old->turn = ++turns;

	for(;;) {
		pending = 0;
		wait = CheckTimers();
		best = NULL;
		// Behind the others of its priority that are ready, as in exec. (Not
		// just the next one in the list: after each short turn of a task
		// with a higher priority it would be the same again)
		for(p = procs; p; p = p->next) {
			if(p->state != READY) continue;
			if(!best || p->pr.pr_Task.tc_Node.ln_Pri > best->pr.pr_Task.tc_Node.ln_Pri ||
			   (p->pr.pr_Task.tc_Node.ln_Pri == best->pr.pr_Task.tc_Node.ln_Pri && (int)(p->turn - best->turn) < 0)) best = p;
		}
		if(best) break;
		if(wait < 0) {
			Message("os4run: all tasks wait for ever\n");
			SystemTasks();
			HostExit(20);
		}
		HostIdle(wait > 1000000 ? 1000000 : wait + 1);
	}
	if(best == old) return;
	old->nest = nest;
	current = best;
	nest = best->nest;
	HostSwitch(old->context, best->context);
	if(dead && dead != current) {
		HostFree(dead->stack);
		HostFreeContext(dead->context);
		HostFree(dead);
		dead = NULL;
	}
}

static void Enter(void) { nest++; }

static void Leave(void) {
	if(nest == 1 && pending) Reschedule();
	nest--;
}

static void OnTick(void) {
	if(nest) {
		pending = 1;
		return;
	}
	nest = 1;
	Reschedule();
	nest = 0;
}

/* Until somebody makes the task READY again. Other tasks run even after
   Forbid(), as with Wait() */
static void Block(int state) {
	current->state = state;
	current->pr.pr_Task.tc_State = TS_WAIT;
	Reschedule();
	current->pr.pr_Task.tc_State = TS_RUN;
}

static void Sleep(unsigned int micro) {
	unsigned int s, m;

	HostClock(&s, &m);
	m += micro % 1000000;
	current->seconds = s + micro / 1000000 + m / 1000000;
	current->micro = m % 1000000;
	Block(SLEEP);
}

static ULONG DoWait(ULONG signals) {
	struct Task *t = &current->pr.pr_Task;

	t->tc_SigWait = signals;
	while(!(t->tc_SigRecvd & signals)) Block(WAIT_SIGNAL);
	signals &= t->tc_SigRecvd;
	t->tc_SigRecvd &= ~signals;
	t->tc_SigWait = 0;
	return signals;
}

/* --- exec.library --- */

static void *Allocate(unsigned int size, unsigned int align, int clear) {
	void *memory;

	if(!size || HostUsed() + size > memoryLimit) return NULL;
	Enter();
	memory = HostAlloc(size, align);
	Leave();
	// (new memory is never 0 by chance)
	if(memory) memset(memory, clear ? 0 : 0xa5, size);
	return memory;
}

static void Release(void *memory) {
	if(!memory) return;
	Enter();
	HostFree(memory);
	Leave();
}

static uint32 Obtained(struct Interface *Self) { return ++Self->Data.RefCount; }
static uint32 Released(struct Interface *Self) { return --Self->Data.RefCount; }

static APTR E_AllocMem(struct ExecIFace *Self, ULONG size, ULONG flags) { return Allocate(size, 16, flags & MEMF_CLEAR); }
static void E_FreeMem(struct ExecIFace *Self, APTR memory, ULONG size) { Release(memory); }
static void E_FreeVec(struct ExecIFace *Self, APTR memory) { Release(memory); }

static APTR AllocVecList(uint32 size, const struct TagItem *tags) {
	uint32 align = 16;
	int clear = 0, value = 0, code = 0;
	void *memory;

	for(; tags && tags->ti_Tag; tags++) switch(tags->ti_Tag) {
	case AVT_Type: code = tags->ti_Data & MEMF_EXECUTABLE; break;
	case AVT_Alignment: align = tags->ti_Data; break;
	case AVT_ClearWithValue: clear = 1; value = tags->ti_Data; break;
	}
	memory = Allocate(size, align, 0);
	if(memory && code) HostExecutable(memory, size);
	return memory && clear ? memset(memory, value, size) : memory;
}

/* The tags of the functions that have them as arguments (these come on the
   stack, one after the other) */
#define TAGS(last) \
	const struct TagItem *tags; \
	va_list args; \
	va_startlinear(args, last); \
	tags = va_getlinearva(args, const struct TagItem *); \
	va_end(args)

static APTR E_AllocVecTagList(struct ExecIFace *Self, uint32 size, const struct TagItem *tags) { return AllocVecList(size, tags); }

static VARARGS68K APTR E_AllocVecTags(struct ExecIFace *Self, uint32 size, ...) {
	TAGS(size);
	return AllocVecList(size, tags);
}

struct Pool { struct List list; int clear; };

static APTR E_CreatePool(struct ExecIFace *Self, ULONG flags, ULONG puddle, ULONG thresh) {
	struct Pool *pool = Allocate(sizeof(*pool), 16, 1);

	if(pool) {
		List_New(&pool->list);
		pool->clear = (flags & MEMF_CLEAR) != 0;
	}
	return pool;
}

static APTR E_AllocPooled(struct ExecIFace *Self, APTR p, ULONG size) {
	struct Pool *pool = p;
	struct Node *node = Allocate(size + 16, 16, pool->clear);

	if(!node) return NULL;
	Enter();
	List_AddTail(&pool->list, node);
	Leave();
	return (char *)node + 16;
}

static void E_FreePooled(struct ExecIFace *Self, APTR pool, APTR memory, ULONG size) {
	if(!memory) return;
	Enter();
	List_Remove((struct Node *)((char *)memory - 16));
	Leave();
	Release((char *)memory - 16);
}

static void E_DeletePool(struct ExecIFace *Self, APTR p) {
	struct Pool *pool = p;
	struct Node *node;

	if(!pool) return;
	while((node = List_RemHead(&pool->list))) Release(node);
	Release(pool);
}

static ULONG E_AvailMem(struct ExecIFace *Self, ULONG flags) {
	return (flags & MEMF_TOTAL) ? memoryLimit : memoryLimit > HostUsed() ? memoryLimit - HostUsed() : 0;
}

static void E_CopyMem(struct ExecIFace *Self, CONST_APTR from, APTR to, ULONG size) { memcpy(to, from, size); }

static void E_NewList(struct ExecIFace *Self, struct List *list) { List_New(list); }
static void E_AddTail(struct ExecIFace *Self, struct List *list, struct Node *node) { List_AddTail(list, node); }
static void E_Remove(struct ExecIFace *Self, struct Node *node) { List_Remove(node); }
static struct Node *E_RemHead(struct ExecIFace *Self, struct List *list) { return List_RemHead(list); }

static void E_AddHead(struct ExecIFace *Self, struct List *list, struct Node *node) {
	node->ln_Succ = list->lh_Head;
	node->ln_Pred = (struct Node *)&list->lh_Head;
	list->lh_Head->ln_Pred = node;
	list->lh_Head = node;
}

static struct Node *E_RemTail(struct ExecIFace *Self, struct List *list) {
	struct Node *node = list->lh_TailPred;

	if(!node->ln_Pred) return NULL;
	List_Remove(node);
	return node;
}

static struct Node *E_FindName(struct ExecIFace *Self, struct List *list, CONST_STRPTR name) {
	struct Node *node;

	for(node = list->lh_Head; node->ln_Succ; node = node->ln_Succ)
		if(node->ln_Name && !strcmp(node->ln_Name, (const char *)name)) return node;
	return NULL;
}

static void E_Forbid(struct ExecIFace *Self) { Enter(); }
static void E_Permit(struct ExecIFace *Self) { Leave(); }

static struct Task *E_FindTask(struct ExecIFace *Self, CONST_STRPTR name) {
	struct Proc *p;

	if(!name) return &current->pr.pr_Task;
	for(p = procs; p; p = p->next) if(!strcmp(p->name, (const char *)name)) return &p->pr.pr_Task;
	return NULL;
}

static BYTE E_SetTaskPri(struct ExecIFace *Self, struct Task *task, BYTE priority) {
	BYTE old = task->tc_Node.ln_Pri;

	Enter();
	task->tc_Node.ln_Pri = priority;
	pending = 1;
	Leave();
	return old;
}

static ULONG E_SetSignal(struct ExecIFace *Self, ULONG new, ULONG mask) {
	struct Task *t = &current->pr.pr_Task;
	ULONG old;

	Enter();
	old = t->tc_SigRecvd;
	t->tc_SigRecvd = (old & ~mask) | (new & mask);
	Leave();
	return old;
}

static ULONG E_Wait(struct ExecIFace *Self, ULONG signals) {
	Enter();
	signals = DoWait(signals);
	Leave();
	return signals;
}

static void E_Signal(struct ExecIFace *Self, struct Task *task, ULONG signals) {
	Enter();
	DoSignal((struct Proc *)task, signals);
	Leave();
}

/* Ctrl-C in the shell */
void Break(void) {
	Enter();
	DoSignal(firstProc, SIGBREAKF_CTRL_C);
	Leave();
}

static BYTE E_AllocSignal(struct ExecIFace *Self, BYTE number) {
	struct Task *t = &current->pr.pr_Task;

	if(number < 0) {
		for(number = 31; number >= 16; number--) if(!(t->tc_SigAlloc & (1UL << number))) break;
		if(number < 16) return -1;
	}
	else if(t->tc_SigAlloc & (1UL << number)) return -1;
	t->tc_SigAlloc |= 1UL << number;
	Enter();
	t->tc_SigRecvd &= ~(1UL << number);
	Leave();
	return number;
}

static void E_FreeSignal(struct ExecIFace *Self, BYTE number) {
	if(number >= 0) current->pr.pr_Task.tc_SigAlloc &= ~(1UL << number);
}

static struct MsgPort *E_CreateMsgPort(struct ExecIFace *Self) {
	struct MsgPort *port = Allocate(sizeof(*port), 16, 1);
	BYTE bit;

	if(!port) return NULL;
	bit = E_AllocSignal(Self, -1);
	if(bit < 0) {
		Release(port);
		return NULL;
	}
	port->mp_Node.ln_Type = NT_MSGPORT;
	port->mp_Flags = PA_SIGNAL;
	port->mp_SigBit = bit;
	port->mp_SigTask = &current->pr.pr_Task;
	List_New(&port->mp_MsgList);
	return port;
}

static void E_DeleteMsgPort(struct ExecIFace *Self, struct MsgPort *port) {
	if(!port) return;
	if(port->mp_SigTask != &current->pr.pr_Task) Message("os4run: DeleteMsgPort() from another task\n");
	E_FreeSignal(Self, port->mp_SigBit);
	Release(port);
}

static void E_AddPort(struct ExecIFace *Self, struct MsgPort *port) {
	Enter();
	List_New(&port->mp_MsgList);
	List_AddTail(&ports, &port->mp_Node);
	Leave();
}

static struct MsgPort *E_FindPort(struct ExecIFace *Self, CONST_STRPTR name) {
	return (struct MsgPort *)E_FindName(Self, &ports, name);
}

static void E_PutMsg(struct ExecIFace *Self, struct MsgPort *port, struct Message *message) {
	Enter();
	DoPut(port, message, NT_MESSAGE);
	Leave();
}

static struct Message *E_GetMsg(struct ExecIFace *Self, struct MsgPort *port) {
	struct Node *node;

	Enter();
	node = List_RemHead(&port->mp_MsgList);
	Leave();
	return (struct Message *)node;
}

static void E_ReplyMsg(struct ExecIFace *Self, struct Message *message) {
	Enter();
	if(message->mn_ReplyPort) DoPut(message->mn_ReplyPort, message, NT_REPLYMSG);
	else message->mn_Node.ln_Type = NT_FREEMSG;
	Leave();
}

static struct Message *E_WaitPort(struct ExecIFace *Self, struct MsgPort *port) {
	Enter();
	while(!port->mp_MsgList.lh_Head->ln_Succ) DoWait(1UL << port->mp_SigBit);
	Leave();
	return (struct Message *)port->mp_MsgList.lh_Head;
}

/* ss_Owner has it alone; without one, ss_NestCount tasks share it */
static void E_InitSemaphore(struct ExecIFace *Self, struct SignalSemaphore *s) {
	List_New((struct List *)&s->ss_WaitQueue);
	s->ss_NestCount = 0;
	s->ss_Owner = NULL;
	s->ss_QueueCount = -1;
	s->ss_Link.ln_Type = NT_SIGNALSEM;
}

static int Attempt(struct SignalSemaphore *s, int shared) {
	struct Task *me = &current->pr.pr_Task;

	if(s->ss_NestCount && s->ss_Owner != me && !(shared && !s->ss_Owner)) return 0;
	if(!s->ss_NestCount) s->ss_Owner = shared ? NULL : me;
	s->ss_NestCount++;
	s->ss_QueueCount++;
	return 1;
}

static LONG E_AttemptSemaphore(struct ExecIFace *Self, struct SignalSemaphore *s) {
	int ok;

	Enter();
	ok = Attempt(s, 0);
	Leave();
	return ok;
}

static void Obtain(struct SignalSemaphore *s, int shared) {
	static unsigned int count;

	Enter();
	if(!Attempt(s, shared)) {
		s->ss_QueueCount++;
		current->semaphore = s;
		current->shared = shared;
		current->order = ++count;
		while(current->semaphore) Block(WAIT_SEMAPHORE);
	}
	Leave();
}

static void E_ObtainSemaphore(struct ExecIFace *Self, struct SignalSemaphore *s) { Obtain(s, 0); }
static void E_ObtainSemaphoreShared(struct ExecIFace *Self, struct SignalSemaphore *s) { Obtain(s, 1); }

/* As in exec the one that has waited longest has the semaphore from now on, not when it runs */
static void E_ReleaseSemaphore(struct ExecIFace *Self, struct SignalSemaphore *s) {
	struct Proc *p, *first;

	Enter();
	if(s->ss_NestCount <= 0 || (s->ss_Owner && s->ss_Owner != &current->pr.pr_Task)) {
		Message("os4run: %s releases a semaphore that it does not have\n", current->name);
		HostExit(20);
	}
	s->ss_QueueCount--;
	if(!--s->ss_NestCount) {
		s->ss_Owner = NULL;
		do {
			first = NULL;
			for(p = procs; p; p = p->next) if(p->state == WAIT_SEMAPHORE && p->semaphore == s && (!s->ss_NestCount || p->shared) &&
				(!first || (int)(p->order - first->order) < 0)) first = p;
			if(!first) break;
			if(!first->shared) s->ss_Owner = &first->pr.pr_Task;
			s->ss_NestCount++;
			first->semaphore = NULL;
			MakeReady(first);
		} while(first->shared);
	}
	Leave();
}

/* --- libraries, interfaces and timer.device --- */

struct Known {
	struct Library *base;
	const char *name, *interface;
	void *table;
	unsigned int size;
};

static struct ExecIFace iExec;
static struct DebugIFace iDebug;
static struct DOSIFace iDOS;
static struct UtilityIFace iUtility;
static struct TimerIFace iTimer;
static struct SocketIFace iSocket;

static struct Library dosBase, utilityBase, timerBase, socketBase;

static struct Process *NewProcess(const struct TagItem *tags);
static BPTR NewLock(const char *path);
#include "windows.c"


static struct Known known[] = {
	{ (struct Library *)&execBase, "exec.library", "main", &iExec, sizeof(iExec) },
	{ (struct Library *)&execBase, "exec.library", "debug", &iDebug, sizeof(iDebug) },
	{ &dosBase, "dos.library", "main", &iDOS, sizeof(iDOS) },
	{ &utilityBase, "utility.library", "main", &iUtility, sizeof(iUtility) },
	{ &timerBase, "timer.device", "main", &iTimer, sizeof(iTimer) },
	{ &socketBase, "bsdsocket.library", "main", &iSocket, sizeof(iSocket) },
	// (only with OS4RUN_INPUT, windows.c)
	{ (struct Library *)&intuitionBase, "intuition.library", "main", &iIntuition, sizeof(iIntuition) },
	{ (struct Library *)&graphicsBase, "graphics.library", "main", &iGraphics, sizeof(iGraphics) },
	{ &layersBase, "layers.library", "main", &iLayers, sizeof(iLayers) },
	{ &gadtoolsBase, "gadtools.library", "main", &iGadTools, sizeof(iGadTools) },
	{ &keymapBase, "keymap.library", "main", &iKeymap, sizeof(iKeymap) },
	{ &cyberBase, "cybergraphics.library", "main", &iCyber, sizeof(iCyber) },
	{ &workbenchBase, "workbench.library", "main", &iWorkbench, sizeof(iWorkbench) },
	{ NULL }
};

static const char *const names[] = {
#include "names.h"
	NULL
};

/* A program called a function that is not here: slot is the number of the
   interface and of the function */
void SystemMissing(unsigned int slot, void *caller) {
	struct Known *k = &known[slot >> 16];
	const char *const *n = names;
	unsigned int i = slot & 0xffff;

	nest++;
	// names.h: for each interface its name, its functions, ""
	while(*n && strcmp(*n, k == &known[1] ? "debug" : k->name)) n++;
	while(*n && **n && i--) n++;
	Message("os4run: %s calls %s of %s, which os4run does not have (from %p)\n", current ? current->name : "?", *n ? *n : "?", k->name, caller);
	HostExit(20);
}

__asm__(
	".text\n"
	"MissingEntry:\n"
	"	mr	3,11\n"
	"	mflr	4\n"
	"	b	SystemMissing\n"
);
extern char MissingEntry[];

static void FillInterface(int number) {
	struct Known *k = &known[number];
	unsigned int count = (k->size - sizeof(struct InterfaceData)) / 4, i;
	unsigned int *code = HostAllocCode(count * 24);
	void **slot = (void **)((char *)k->table + sizeof(struct InterfaceData));
	struct Interface *interface = k->table;

	for(i = 0; i < count; i++) {
		unsigned int id = (number << 16) | (i + 1), target = (unsigned int)MissingEntry, *c = code + i * 6;

		c[0] = 0x3d600000 | (id >> 16);			/* lis r11 */
		c[1] = 0x616b0000 | (id & 0xffff);		/* ori r11 */
		c[2] = 0x3d800000 | (target >> 16);
		c[3] = 0x618c0000 | (target & 0xffff);
		c[4] = 0x7d8903a6;				/* mtctr r12 */
		c[5] = 0x4e800420;				/* bctr */
		slot[i] = c;
	}
	__builtin___clear_cache((char *)code, (char *)(code + count * 6));
	interface->Data.LibBase = k->base;
	interface->Data.Link.ln_Name = (char *)k->interface;
	interface->Data.RefCount = interface->Data.Version = 1;
	interface->Obtain = Obtained;
	interface->Release = Released;
	k->base->lib_Node.ln_Name = (char *)k->name;
	k->base->lib_Version = 53;
}

/* Every task gets a bsdsocket.library of its own */
struct SocketBase {
	struct Library library;	/* first */
	struct SocketIFace interface;
	LONG *error, ownError;
	ULONG breaks;
};

static struct Library *OpenSockets(void) {
	struct SocketBase *b = HostGetenv("OS4RUN_NONET") ? NULL : Allocate(sizeof(*b), 16, 1);

	if(!b) return NULL;
	b->library = socketBase;
	b->library.lib_OpenCnt = 1;
	b->interface = iSocket;
	b->interface.Data.LibBase = &b->library;
	b->error = &b->ownError;
	b->breaks = SIGBREAKF_CTRL_C;
	return &b->library;
}

static struct Library *E_OpenLibrary(struct ExecIFace *Self, CONST_STRPTR name, ULONG version) {
	struct Known *k;

	for(k = known; k->base; k++) if(!strcmp(k->name, (const char *)name)) {
		if(!inputFile && k > &known[5]) break;
		if(k->base->lib_Version < version) return NULL;
		if(k->base == &socketBase) return OpenSockets();
		k->base->lib_OpenCnt++;
		return k->base;
	}
	if(debug) Message("os4run: no %s\n", name);
	return NULL;
}

static void E_CloseLibrary(struct ExecIFace *Self, struct Library *base) {
	if(base) base->lib_OpenCnt--;
	if(base && base->lib_Node.ln_Name == socketBase.lib_Node.ln_Name) Release(base);
}

static struct Interface *E_GetInterface(struct ExecIFace *Self, struct Library *base, CONST_STRPTR name, ULONG version, const struct TagItem *tags) {
	struct Known *k;

	if(base->lib_Node.ln_Name == socketBase.lib_Node.ln_Name) {
		struct SocketBase *b = (struct SocketBase *)base;
		b->interface.Data.RefCount++;
		return (struct Interface *)&b->interface;
	}
	for(k = known; k->base; k++) if(k->base == base && !strcmp(k->interface, (const char *)name)) {
		((struct Interface *)k->table)->Data.RefCount++;
		return k->table;
	}
	return NULL;
}

static void E_DropInterface(struct ExecIFace *Self, struct Interface *interface) {
	if(interface) interface->Data.RefCount--;
}

/* (nothing is known: a plain PowerPC) */
static VARARGS68K void E_GetCPUInfoTags(struct ExecIFace *Self, ...) {
	int i;
	TAGS(Self);

	for(i = 0; tags[i].ti_Tag; i++) *(ULONG *)tags[i].ti_Data = 0;
}

static struct Resident *E_FindResident(struct ExecIFace *Self, CONST_STRPTR name) { return NULL; }

static struct IORequest *E_CreateIORequest(struct ExecIFace *Self, const struct MsgPort *port, ULONG size) {
	struct IORequest *io = port ? Allocate(size, 16, 1) : NULL;

	if(io) {
		io->io_Message.mn_Node.ln_Type = NT_REPLYMSG;
		io->io_Message.mn_ReplyPort = (struct MsgPort *)port;
		io->io_Message.mn_Length = size;
	}
	return io;
}

static void E_DeleteIORequest(struct ExecIFace *Self, struct IORequest *io) { Release(io); }

static LONG E_OpenDevice(struct ExecIFace *Self, CONST_STRPTR name, ULONG unit, struct IORequest *io, ULONG flags) {
	if(inputFile && !strcmp((const char *)name, "clipboard.device")) {
		io->io_Device = (struct Device *)&clipboardBase;
		return io->io_Error = 0;
	}
	if(inputFile && !strcmp((const char *)name, "input.device")) {
		io->io_Device = (struct Device *)&inputBase;
		return io->io_Error = 0;
	}
	if(strcmp((const char *)name, "timer.device")) {
		if(debug) Message("os4run: no %s\n", name);
		io->io_Device = NULL;
		return io->io_Error = IOERR_OPENFAIL;
	}
	io->io_Device = (struct Device *)&timerBase;
	io->io_Unit = (struct Unit *)unit;
	return io->io_Error = 0;
}

static void E_CloseDevice(struct ExecIFace *Self, struct IORequest *io) { io->io_Device = NULL; }

static void SystemTime(struct TimeVal *to) {
	unsigned int s, m;

	HostTime(&s, &m);
	to->Seconds = s - AMIGA_EPOCH;
	to->Microseconds = m;
}

static void E_BeginIO(struct ExecIFace *Self, struct IORequest *io) {
	struct TimeRequest *t = (struct TimeRequest *)io;
	unsigned int s, m, unit = (unsigned int)io->io_Unit;

	Enter();
	io->io_Message.mn_Node.ln_Type = NT_MESSAGE;
	io->io_Error = 0;
	if(io->io_Device == (struct Device *)&clipboardBase || io->io_Device == (struct Device *)&inputBase) {
		if(io->io_Device == (struct Device *)&inputBase) InputIO((struct IOStdReq *)io);
		else ClipboardIO((struct IOClipReq *)io);
		if(!(io->io_Flags & IOF_QUICK)) DoPut(io->io_Message.mn_ReplyPort, &io->io_Message, NT_REPLYMSG);
		Leave();
		return;
	}
	if(io->io_Command == TR_ADDREQUEST) {
		io->io_Flags &= ~IOF_QUICK;
		HostClock(&s, &m);
		if(unit == UNIT_WAITUNTIL) {
			struct TimeVal now;

			SystemTime(&now);
			if(Later(now.Seconds, now.Microseconds, t->Time.Seconds, t->Time.Microseconds)) t->Time = now;
			t->Time.Seconds -= now.Seconds;
			if(t->Time.Microseconds < now.Microseconds) {
				t->Time.Seconds--;
				t->Time.Microseconds += 1000000;
			}
			t->Time.Microseconds -= now.Microseconds;
		}
		else if(unit == UNIT_ECLOCK) {
			// (the E clock runs with 1 MHz here)
			unsigned long long wait = ((unsigned long long)t->Time.Seconds << 32) | t->Time.Microseconds;

			t->Time.Seconds = 0;
			while(wait >= 1000000 && t->Time.Seconds < 100000) {
				wait -= 1000000;
				t->Time.Seconds++;
			}
			t->Time.Microseconds = wait;
		}
		m += t->Time.Microseconds;
		t->Time.Seconds += s + m / 1000000;
		t->Time.Microseconds = m % 1000000;
		List_AddTail(&timers, &io->io_Message.mn_Node);
	}
	else {
		if(io->io_Command == TR_GETSYSTIME) SystemTime(&t->Time);
		else io->io_Error = IOERR_NOCMD;
		if(!(io->io_Flags & IOF_QUICK)) DoPut(io->io_Message.mn_ReplyPort, &io->io_Message, NT_REPLYMSG);
	}
	Leave();
}

static void E_SendIO(struct ExecIFace *Self, struct IORequest *io) {
	io->io_Flags = 0;
	E_BeginIO(Self, io);
}

static struct IORequest *E_CheckIO(struct ExecIFace *Self, struct IORequest *io) {
	return (io->io_Flags & IOF_QUICK) || io->io_Message.mn_Node.ln_Type == NT_REPLYMSG ? io : NULL;
}

static BYTE E_WaitIO(struct ExecIFace *Self, struct IORequest *io) {
	if(!(io->io_Flags & IOF_QUICK)) {
		Enter();
		while(io->io_Message.mn_Node.ln_Type != NT_REPLYMSG) DoWait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
		List_Remove(&io->io_Message.mn_Node);
		Leave();
	}
	return io->io_Error;
}

static BYTE E_DoIO(struct ExecIFace *Self, struct IORequest *io) {
	io->io_Flags = IOF_QUICK;
	E_BeginIO(Self, io);
	return E_WaitIO(Self, io);
}

static void E_AbortIO(struct ExecIFace *Self, struct IORequest *io) {
	struct Node *node;

	Enter();
	for(node = timers.lh_Head; node->ln_Succ; node = node->ln_Succ) if(node == &io->io_Message.mn_Node) {
		List_Remove(node);
		io->io_Error = IOERR_ABORTED;
		DoPut(io->io_Message.mn_ReplyPort, &io->io_Message, NT_REPLYMSG);
		break;
	}
	Leave();
}

static ULONG T_ReadEClock(struct TimerIFace *Self, struct EClockVal *to) {
	unsigned int s, m;
	unsigned long long value;

	Enter();
	HostClock(&s, &m);
	Leave();
	value = (unsigned long long)s * 1000000 + m;
	to->ev_hi = value >> 32;
	to->ev_lo = value;
	return 1000000;
}

static void T_GetSysTime(struct TimerIFace *Self, struct TimeVal *to) {
	Enter();
	SystemTime(to);
	Leave();
}

static uint32 D_ReadTaskContext(struct DebugIFace *Self, struct Task *task, struct ExceptionContext *to, uint32 flags) {
	// (a task that was interrupted has all of them on its stack, too)
	Enter();
	memcpy(to->gpr, HostRegisters(((struct Proc *)task)->context), 32 * 4);
	Leave();
	return flags;
}

static VARARGS68K void E_DebugPrintF(struct ExecIFace *Self, CONST_STRPTR format, ...) {
	char text[1024];
	va_list args;
	int n;

	va_startlinear(args, format);
	Enter();
	n = HostFormat(text, sizeof(text), (const char *)format, va_getlinearva(args, void *));
	HostWrite(2, text, n < sizeof(text) ? n : sizeof(text) - 1);
	Leave();
	va_end(args);
}

/* --- dos.library --- */

/* A lock is the path of Linux */
struct HostLock {
	unsigned int magic;
	void *dir;		/* ExNext() */
	char path[1024];
};

struct HostFile {
	struct FileHandle fh;	/* first */
	int fd;			/* -1: NIL: */
	int used;		/* bytes to write */
	int back;		/* UnGetC() or -1 */
	char path[1024];
	char buffer[1024];
};

#define LOCK_MAGIC	0x4c4f434b

static struct { char name[16], path[1024]; } assigns[16];

static LONG Error(LONG code) {
	current->pr.pr_Result2 = code;
	return 0;
}

static LONG NotFound(void) { return Error(ERROR_OBJECT_NOT_FOUND); }

static int SameName(const char *a, const char *b, int length) {
	int i;

	for(i = 0; i < length; i++) if((a[i] | 32) != (b[i] | 32)) return 0;
	return !b[length];
}

/* The path of Linux for a name of the Amiga, "a//b" is next to "a" */
static int Resolve(const char *name, char *to) {
	const char *colon = strchr(name, ':'), *p = name;
	char *end;
	int i, size;

	if(colon) {
		if(colon == name) strcpy(to, hostRoot);
		else if(SameName(name, "PROGDIR", colon - name)) strcpy(to, ((struct HostLock *)BADDR(current->pr.pr_ProgramDir))->path);
		else {
			for(i = 0; assigns[i].name[0]; i++) if(SameName(name, assigns[i].name, colon - name)) break;
			if(!assigns[i].name[0]) return NotFound();
			strcpy(to, assigns[i].path);
		}
		p = colon + 1;
	}
	else strcpy(to, current->pr.pr_CurrentDir ? ((struct HostLock *)BADDR(current->pr.pr_CurrentDir))->path : hostRoot);
	end = to + strlen(to);
	if(end > to && end[-1] == '/') *--end = 0;
	while(*p) {
		const char *slash = strchr(p, '/');

		size = slash ? slash - p : strlen(p);
		if(!size) {
			char *last = strrchr(to, '/');

			if(last) *last = 0;
		}
		else {
			end = to + strlen(to);
			if(end - to + size > 1000) return Error(ERROR_LINE_TOO_LONG);
			*end = '/';
			memcpy(end + 1, p, size);
			end[size + 1] = 0;
		}
		p += size;
		if(*p) p++;
	}
	if(!*to) strcpy(to, "/");
	return 1;
}

#define LINUX(name, bad) \
	char path[1024]; \
	if(!Resolve((const char *)(name), path)) return bad

static BPTR NewLock(const char *path) {
	struct HostLock *lock = Allocate(sizeof(*lock), 16, 1);

	if(!lock) return Error(ERROR_NO_FREE_STORE);
	lock->magic = LOCK_MAGIC;
	strcpy(lock->path, path);
	return MKBADDR(lock);
}

static BPTR D_Lock(struct DOSIFace *Self, CONST_STRPTR name, LONG mode) {
	struct HostStat s;
	int rc;
	LINUX(name, 0);

	Enter();
	rc = HostStat(path, &s);
	Leave();
	return rc ? NotFound() : NewLock(path);
}

static void D_UnLock(struct DOSIFace *Self, BPTR b) {
	struct HostLock *lock = BADDR(b);

	if(!lock) return;
	if(lock->magic != LOCK_MAGIC) Message("os4run: UnLock() of something else\n");
	Enter();
	if(lock->dir) HostCloseDir(lock->dir);
	Leave();
	Release(lock);
}

static BPTR D_DupLock(struct DOSIFace *Self, BPTR b) { return b ? NewLock(((struct HostLock *)BADDR(b))->path) : 0; }

static LONG D_SameLock(struct DOSIFace *Self, BPTR a, BPTR b) {
	return a && b && !strcmp(((struct HostLock *)BADDR(a))->path, ((struct HostLock *)BADDR(b))->path) ? LOCK_SAME : LOCK_SAME_VOLUME;
}

static BPTR D_ParentDir(struct DOSIFace *Self, BPTR b) {
	char path[1024], *slash;

	strcpy(path, b ? ((struct HostLock *)BADDR(b))->path : hostRoot);
	slash = strrchr(path, '/');
	if(!path[1]) return Error(0);
	slash[slash == path] = 0;
	return NewLock(path);
}

static LONG NameOf(const char *path, STRPTR to, LONG size) {
	const char *best = "ROOT";
	int length = 0, i;

	if(path[0] == '/' && !path[1]) path = "";
	for(i = 0; assigns[i].name[0]; i++) {
		int n = strlen(assigns[i].path);

		if(n > length && n > 1 && !strncmp(path, assigns[i].path, n) && (!path[n] || path[n] == '/')) {
			best = assigns[i].name;
			length = n;
		}
	}
	path += length;
	if(*path == '/') path++;
	if(strlen(best) + strlen(path) + 2 > size) return Error(ERROR_LINE_TOO_LONG);
	strcpy((char *)to, best);
	strcat((char *)to, ":");
	strcat((char *)to, path);
	return DOSTRUE;
}

static LONG D_NameFromLock(struct DOSIFace *Self, BPTR b, STRPTR to, LONG size) {
	return NameOf(b ? ((struct HostLock *)BADDR(b))->path : hostRoot, to, size);
}

static void ToStamp(unsigned int seconds, struct DateStamp *to) {
	seconds = seconds > AMIGA_EPOCH ? seconds - AMIGA_EPOCH : 0;
	to->ds_Days = seconds / DAY;
	to->ds_Minute = seconds % DAY / 60;
	to->ds_Tick = seconds % 60 * 50;
}

static LONG Fill(struct FileInfoBlock *fib, const char *path, struct HostStat *s) {
	const char *name = strrchr(path, '/');

	memset(fib, 0, sizeof(*fib));
	name = name ? name + 1 : path;
	strncpy((char *)fib->fib_FileName, name, sizeof(fib->fib_FileName) - 1);
	fib->fib_DirEntryType = s->directory ? ST_USERDIR : ST_FILE;
	fib->fib_Size = s->size;
	fib->fib_NumBlocks = (s->size + 511) / 512;
	fib->fib_Protection = s->writable ? 0 : 5 /* (not to be written, not to be deleted) */;
	ToStamp(s->seconds, &fib->fib_Date);
	return DOSTRUE;
}

static LONG D_Examine(struct DOSIFace *Self, BPTR b, struct FileInfoBlock *fib) {
	struct HostLock *lock = BADDR(b);
	struct HostStat s;
	int rc;

	Enter();
	rc = HostStat(lock->path, &s);
	if(lock->dir) HostCloseDir(lock->dir);
	lock->dir = NULL;
	Leave();
	return rc ? NotFound() : Fill(fib, lock->path, &s);
}

static LONG D_ExNext(struct DOSIFace *Self, BPTR b, struct FileInfoBlock *fib) {
	struct HostLock *lock = BADDR(b);
	const char *name;
	char path[2048];
	struct HostStat s;

	Enter();
	if(!lock->dir) lock->dir = HostOpenDir(lock->path);
	do {
		name = lock->dir ? HostNextDir(lock->dir) : NULL;
		if(name) {
			strcpy(path, lock->path);
			strcat(path, "/");
			strcat(path, name);
		}
	} while(name && HostStat(path, &s));
	Leave();
	return name ? Fill(fib, path, &s) : Error(ERROR_NO_MORE_ENTRIES);
}

static BPTR NewFile(int fd, const char *path) {
	struct HostFile *file = Allocate(sizeof(*file), 16, 1);

	if(!file) return Error(ERROR_NO_FREE_STORE);
	file->fd = fd;
	file->back = -1;
	file->fh.fh_StructSize = sizeof(file->fh);
	file->fh.fh_Interactive = fd >= 0 && HostTty(fd);
	strcpy(file->path, path);
	return MKBADDR(file);
}

static BPTR D_Open(struct DOSIFace *Self, CONST_STRPTR name, LONG mode) {
	const char *n = (const char *)name;
	struct HostStat s;
	int fd;

	if(!strncmp(n, "NIL:", 4)) return NewFile(-1, "NIL:");
	if(!strcmp(n, "*") || !strcmp(n, "CONSOLE:")) return NewFile(mode == MODE_NEWFILE ? 1 : 0, "*");
	{
		LINUX(name, 0);
		Enter();
		if(mode == MODE_OLDFILE && HostStat(path, &s)) fd = -1;
		else if(!HostStat(path, &s) && s.directory) fd = -2;
		else fd = HostOpen(path, mode == MODE_NEWFILE ? 1 : mode == MODE_READWRITE ? 3 : 2);
		Leave();
		if(fd == -2) return Error(ERROR_OBJECT_WRONG_TYPE);
		return fd < 0 ? NotFound() : NewFile(fd, path);
	}
}

static int DoFlush(struct HostFile *file) {
	int rc = 0;

	Enter();
	if(file->used && file->fd >= 0) rc = HostWrite(file->fd, file->buffer, file->used);
	file->used = 0;
	Leave();
	return rc < 0 ? Error(ERROR_DISK_FULL) : DOSTRUE;
}

static LONG D_FFlush(struct DOSIFace *Self, BPTR b) { return b ? DoFlush(BADDR(b)) : DOSTRUE; }

/* --- handles of a handler in the program itself (java_lang_VMProcess.c) --- */

struct HostPacket {
	struct Message message;
	struct DosPacket packet;
	BPTR handle;
	char data[4096];
};

static struct HostPacket *NewPacket(BPTR handle, LONG type, int port) {
	struct HostPacket *p = Allocate(sizeof(*p), 16, 1);

	p->message.mn_Node.ln_Name = (char *)&p->packet;
	p->packet.dp_Link = &p->message;
	p->packet.dp_Type = type;
	p->packet.dp_Arg1 = ((struct HostFile *)BADDR(handle))->fh.fh_Arg1;
	p->packet.dp_Arg2 = (LONG)p->data;
	p->handle = handle;
	if(port) p->packet.dp_Port = E_CreateMsgPort(&iExec);
	return p;
}

static void SendPacket(struct HostPacket *p, LONG length) {
	p->packet.dp_Arg3 = length;
	E_PutMsg(&iExec, ((struct HostFile *)BADDR(p->handle))->fh.fh_MsgPort, &p->message);
}

static LONG D_ReplyPkt(struct DOSIFace *Self, struct DosPacket *packet, LONG result, LONG error) {
	packet->dp_Res1 = result;
	packet->dp_Res2 = error;
	E_PutMsg(&iExec, packet->dp_Port, packet->dp_Link);
	return DOSTRUE;
}

static LONG D_Close(struct DOSIFace *Self, BPTR b) {
	struct HostFile *file = BADDR(b);

	if(!file) return DOSTRUE;
	if(file->fh.fh_MsgPort) {
		struct HostPacket *packet = NewPacket(b, ACTION_END, 1);

		SendPacket(packet, 0);
		E_WaitPort(&iExec, packet->packet.dp_Port);
		E_DeleteMsgPort(&iExec, packet->packet.dp_Port);
		Release(packet);
	}
	DoFlush(file);
	Enter();
	if(file->fd > 2) HostClose(file->fd);
	Leave();
	Release(file);
	return DOSTRUE;
}

/* A task that waits for the keyboard does not stop the others */
static LONG WaitInput(struct HostFile *file, int micro) {
	int ready;

	if(file->back >= 0 || file->fd > 2) return DOSTRUE;
	if(file->fd < 0) return DOSFALSE;
	for(;;) {
		Enter();
		ready = HostReady(file->fd, 0);
		if(!ready && micro) {
			Sleep(10000);
			micro = micro > 10000 || micro < 0 ? micro - (micro > 0 ? 10000 : 0) : 0;
			Leave();
			continue;
		}
		Leave();
		return ready ? DOSTRUE : DOSFALSE;
	}
}

static LONG D_Read(struct DOSIFace *Self, BPTR b, APTR to, LONG length) {
	struct HostFile *file = BADDR(b);
	int n;

	if(!file || file->fd < 0 || length <= 0) return 0;
	if(file->back >= 0) {
		*(UBYTE *)to = file->back;
		file->back = -1;
		return 1;
	}
	if(file->used) DoFlush(file);
	WaitInput(file, -1);
	Enter();
	n = HostRead(file->fd, to, length);
	Leave();
	if(n < 0) Error(ERROR_READ_PROTECTED);
	return n;
}

static LONG D_Write(struct DOSIFace *Self, BPTR b, CONST_APTR from, LONG length) {
	struct HostFile *file = BADDR(b);
	int n;

	if(!file || file->fd < 0) return length;
	if(file->used) DoFlush(file);
	Enter();
	n = HostWrite(file->fd, from, length);
	Leave();
	if(n < 0) Error(ERROR_WRITE_PROTECTED);
	return n;
}

static LONG Buffered(struct HostFile *file, const char *from, int length) {
	int i, line = 0;

	if(!file) return -1;
	for(i = 0; i < length; i++) {
		if(file->used == sizeof(file->buffer)) DoFlush(file);
		file->buffer[file->used++] = from[i];
		if(from[i] == '\n') line = 1;
	}
	if(line && file->fd <= 2) DoFlush(file);
	return length;
}

static ULONG D_FWrite(struct DOSIFace *Self, BPTR b, CONST_APTR from, ULONG size, ULONG count) {
	Buffered(BADDR(b), from, size * count);
	return count;
}

static LONG D_FPutC(struct DOSIFace *Self, BPTR b, LONG c) {
	char text = c;

	Buffered(BADDR(b), &text, 1);
	return c;
}

static LONG D_FPuts(struct DOSIFace *Self, BPTR b, CONST_STRPTR text) {
	Buffered(BADDR(b), (const char *)text, strlen((const char *)text));
	return 0;
}

static LONG D_FGetC(struct DOSIFace *Self, BPTR b) {
	UBYTE c;

	return D_Read(Self, b, &c, 1) == 1 ? c : -1;
}

static LONG Print(BPTR b, const char *format, void *args) {
	char text[2048];
	int n;

	Enter();
	n = HostFormat(text, sizeof(text), format, args);
	Leave();
	return Buffered(BADDR(b), text, n < sizeof(text) ? n : sizeof(text) - 1);
}

static VARARGS68K LONG D_Printf(struct DOSIFace *Self, CONST_STRPTR format, ...) {
	va_list args;
	LONG n;

	va_startlinear(args, format);
	n = Print(current->pr.pr_COS, (const char *)format, va_getlinearva(args, void *));
	va_end(args);
	return n;
}

static VARARGS68K LONG D_FPrintf(struct DOSIFace *Self, BPTR b, CONST_STRPTR format, ...) {
	va_list args;
	LONG n;

	va_startlinear(args, format);
	n = Print(b, (const char *)format, va_getlinearva(args, void *));
	va_end(args);
	return n;
}

static LONG D_PrintFault(struct DOSIFace *Self, LONG code, CONST_STRPTR header) {
	return D_Printf(Self, (CONST_STRPTR)"%s: error %ld\n", header ? (const char *)header : "", code);
}

static LONG D_Seek(struct DOSIFace *Self, BPTR b, LONG position, LONG mode) {
	struct HostFile *file = BADDR(b);
	struct HostStat s;
	int old, size, new;

	if(file->used) DoFlush(file);
	Enter();
	old = HostSeek(file->fd, 0, 1);
	size = HostStatFd(file->fd, &s) ? -1 : (int)s.size;
	new = mode == OFFSET_BEGINNING ? position : mode == OFFSET_END ? size + position : old + position;
	if(old < 0 || new < 0 || new > size) old = -1;
	else HostSeek(file->fd, new, 0);
	Leave();
	if(old < 0) Error(ERROR_SEEK_ERROR);
	return old;
}

static LONG D_SetFileSize(struct DOSIFace *Self, BPTR b, LONG position, LONG mode) {
	struct HostFile *file = BADDR(b);
	struct HostStat s;
	int at, rc;

	if(file->used) DoFlush(file);
	Enter();
	at = HostSeek(file->fd, 0, 1);
	HostStatFd(file->fd, &s);
	if(mode == OFFSET_END) position += s.size;
	else if(mode == OFFSET_CURRENT) position += at;
	rc = HostTruncate(file->fd, position);
	if(at > position) HostSeek(file->fd, position, 0);
	Leave();
	if(!rc) return position;
	Error(ERROR_WRITE_PROTECTED);
	return -1;
}

static LONG D_ExamineFH(struct DOSIFace *Self, BPTR b, struct FileInfoBlock *fib) {
	struct HostFile *file = BADDR(b);
	struct HostStat s;
	int rc;

	if(file->used) DoFlush(file);
	Enter();
	rc = HostStatFd(file->fd, &s);
	Leave();
	return rc ? NotFound() : Fill(fib, file->path, &s);
}

static LONG D_IsInteractive(struct DOSIFace *Self, BPTR b) { return b && ((struct HostFile *)BADDR(b))->fh.fh_Interactive ? DOSTRUE : DOSFALSE; }
static LONG D_WaitForChar(struct DOSIFace *Self, BPTR b, LONG micro) { return WaitInput(BADDR(b), micro); }
static int32 D_LockRecord(struct DOSIFace *Self, BPTR b, int64 offset, int64 length, uint32 mode, uint32 timeout) { return DOSTRUE; }
static int32 D_UnLockRecord(struct DOSIFace *Self, BPTR b, int64 offset, int64 length) { return DOSTRUE; }
static BPTR D_Input(struct DOSIFace *Self) { return current->pr.pr_CIS; }
static BPTR D_Output(struct DOSIFace *Self) { return current->pr.pr_COS; }
static BPTR D_ErrorOutput(struct DOSIFace *Self) { return current->pr.pr_CES ? current->pr.pr_CES : current->pr.pr_COS; }
static LONG D_IoErr(struct DOSIFace *Self) { return current->pr.pr_Result2; }

static LONG D_Fault(struct DOSIFace *Self, LONG code, STRPTR header, STRPTR buffer, LONG size) {
	const char *text = code == 205 ? "object not found" : code == 103 ? "not enough memory available" : code == 212 ? "object is not of required type" : code == 203 ? "object already exists" : NULL;
	char all[300], number[12];
	int n = 0, i;

	all[0] = 0;
	if(header) { strcpy(all, (char *)header); strcat(all, ": "); }
	if(text) strcat(all, text);
	else {
		strcat(all, "Error ");
		for(i = code; i > 0 && n < 11; i /= 10) number[n++] = '0' + i % 10;
		i = strlen(all);
		while(n > 0) all[i++] = number[--n];
		all[i] = 0;
	}
	for(n = 0; all[n] && n < size - 1; n++) buffer[n] = all[n];
	buffer[n] = 0;
	return n;
}
static LONG D_SetIoErr(struct DOSIFace *Self, LONG code) {
	LONG old = current->pr.pr_Result2;

	current->pr.pr_Result2 = code;
	return old;
}

static LONG Finish(int rc) { return rc ? NotFound() : DOSTRUE; }

static LONG D_Delete(struct DOSIFace *Self, CONST_STRPTR name) {
	struct HostStat s;
	int rc;
	LINUX(name, 0);

	Enter();
	rc = HostStat(path, &s) ? 1 : HostIsOpen(path) ? 3 : HostRemove(path) ? 2 : 0;
	Leave();
	if(rc == 3) return Error(ERROR_OBJECT_IN_USE);
	return rc == 2 ? Error(s.directory ? ERROR_DIRECTORY_NOT_EMPTY : ERROR_DELETE_PROTECTED) : Finish(rc);
}

static BPTR D_CreateDir(struct DOSIFace *Self, CONST_STRPTR name) {
	struct HostStat s;
	int rc;
	LINUX(name, 0);

	Enter();
	rc = !HostStat(path, &s) ? 1 : HostMakeDir(path) ? 2 : 0;
	Leave();
	return rc == 1 ? Error(ERROR_OBJECT_EXISTS) : rc ? NotFound() : NewLock(path);
}

static LONG D_Rename(struct DOSIFace *Self, CONST_STRPTR from, CONST_STRPTR name) {
	struct HostStat s;
	char old[1024];
	int rc;
	LINUX(name, 0);

	if(!Resolve((const char *)from, old)) return 0;
	Enter();
	rc = !HostStat(path, &s) ? 2 : HostRename(old, path);
	Leave();
	return rc == 2 ? Error(ERROR_OBJECT_EXISTS) : Finish(rc);
}

static LONG D_SetDate(struct DOSIFace *Self, CONST_STRPTR name, const struct DateStamp *date) {
	int rc;
	LINUX(name, 0);

	Enter();
	rc = HostTouch(path, AMIGA_EPOCH + date->ds_Days * DAY + date->ds_Minute * 60 + date->ds_Tick / 50);
	Leave();
	return Finish(rc);
}

static LONG D_SetProtection(struct DOSIFace *Self, CONST_STRPTR name, ULONG bits) { return DOSTRUE; }

static struct DateStamp *D_DateStamp(struct DOSIFace *Self, struct DateStamp *to) {
	unsigned int s, m;

	Enter();
	HostTime(&s, &m);
	Leave();
	ToStamp(s, to);
	to->ds_Tick += m / 20000;
	return to;
}

static void D_Delay(struct DOSIFace *Self, ULONG ticks) {
	Enter();
	Sleep(ticks * 20000);
	Leave();
}

static LONG D_AddPart(struct DOSIFace *Self, STRPTR to, CONST_STRPTR name, ULONG size) {
	int length = strlen((char *)to);
	int slash = length && to[length - 1] != ':' && to[length - 1] != '/';

	if(strchr((const char *)name, ':')) length = slash = 0;
	if(length + slash + strlen((const char *)name) >= size) return Error(ERROR_LINE_TOO_LONG);
	if(slash) to[length++] = '/';
	strcpy((char *)to + length, (const char *)name);
	return DOSTRUE;
}

static STRPTR D_FilePart(struct DOSIFace *Self, CONST_STRPTR name) {
	const char *p = strrchr((const char *)name, '/');

	if(!p) p = strchr((const char *)name, ':');
	return (STRPTR)(p ? p + 1 : (const char *)name);
}

static LONG D_GetVar(struct DOSIFace *Self, CONST_STRPTR name, STRPTR to, LONG size, ULONG flags) {
	const char *value;
	LONG length;

	Enter();
	value = HostGetenv((const char *)name);
	Leave();
	if(!value) {
		NotFound();
		return -1;
	}
	length = strlen(value);
	Error(length);
	if(size > 0) {
		if(length >= size) length = size - 1;
		memcpy(to, value, length);
		to[length] = 0;
	}
	return length;
}

static LONG D_SetVar(struct DOSIFace *Self, CONST_STRPTR name, CONST_STRPTR value, LONG size, ULONG flags) {
	Enter();
	HostSetenv((const char *)name, (const char *)value);
	Leave();
	return DOSTRUE;
}

static BPTR D_GetProgramDir(struct DOSIFace *Self) { return current->pr.pr_ProgramDir; }
static BPTR D_GetCurrentDir(struct DOSIFace *Self) { return current->pr.pr_CurrentDir; }

static BPTR D_SetProgramDir(struct DOSIFace *Self, BPTR lock) {
	BPTR old = current->pr.pr_ProgramDir;

	current->pr.pr_ProgramDir = lock;
	return old;
}

static BPTR D_SetCurrentDir(struct DOSIFace *Self, BPTR lock) {
	BPTR old = current->pr.pr_CurrentDir;

	current->pr.pr_CurrentDir = lock;
	return old;
}

static APTR D_SetProcWindow(struct DOSIFace *Self, APTR window) {
	APTR old = current->pr.pr_WindowPtr;

	current->pr.pr_WindowPtr = window;
	return old;
}

static struct CommandLineInterface *D_Cli(struct DOSIFace *Self) { return BADDR(current->pr.pr_CLI); }

static LONG D_GetCliProgramName(struct DOSIFace *Self, STRPTR to, LONG size) {
	if(!current->pr.pr_CLI || strlen(current->program) >= size) return DOSFALSE;
	strcpy((char *)to, current->program);
	return DOSTRUE;
}

static LONG D_SetCliProgramName(struct DOSIFace *Self, CONST_STRPTR name) { return DOSTRUE; }
static STRPTR D_GetArgStr(struct DOSIFace *Self) { return (STRPTR)current->args; }
static int cliNumber;
static ULONG D_MaxCli(struct DOSIFace *Self) { return cliNumber; }

static struct Process *D_FindCliProc(struct DOSIFace *Self, ULONG number) {
	struct Proc *p;

	for(p = procs; p; p = p->next) if(p->pr.pr_CLI && p->pr.pr_CliNum == number) return &p->pr;
	return NULL;
}

static LONG D_Info(struct DOSIFace *Self, BPTR lock, struct InfoData *info) {
	memset(info, 0, sizeof(*info));
	info->id_DiskState = 82; /* ID_VALIDATED */
	info->id_NumBlocks = 1000000;
	info->id_NumBlocksUsed = 1000;
	info->id_BytesPerBlock = 512;
	info->id_DiskType = ID_DOS_DISK;
	return DOSTRUE;
}

static struct DosList *D_LockDosList(struct DOSIFace *Self, ULONG flags) { return (struct DosList *)&dosBase; }
static struct DosList *D_NextDosEntry(struct DOSIFace *Self, const struct DosList *list, ULONG flags) { return NULL; }
static void D_UnLockDosList(struct DOSIFace *Self, ULONG flags) { }

/* --- starting programs: each in an os4run of its own --- */

/* Waits for the program; its input and output are handles as above */
static LONG RunHost(const char *path, const char *args, BPTR in, BPTR out) {
	struct HostPacket *read = NewPacket(in, ACTION_READ, 1), *write = NewPacket(out, ACTION_WRITE, 1);
	struct HostLock *dir = BADDR(current->pr.pr_CurrentDir);
	int to, from, child, writing = 0, more = 1, n, busy;

	Enter();
	child = HostStart(path, args, dir ? dir->path : hostRoot, &to, &from);
	Leave();
	if(child < 0) {
		NotFound();
		return -1;
	}
	SendPacket(read, sizeof(read->data));
	while(more || writing) {
		busy = 0;
		if(E_SetSignal(&iExec, 0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) HostBreak(child);
		if(E_GetMsg(&iExec, read->packet.dp_Port)) {
			n = read->packet.dp_Res1;
			Enter();
			if(n <= 0 || HostWrite(to, read->data, n) != n) n = 0;
			if(!n) {
				HostClose(to);
				to = -1;
			}
			Leave();
			if(n) SendPacket(read, sizeof(read->data));
			busy = 1;
		}
		if(writing && E_GetMsg(&iExec, write->packet.dp_Port)) writing = 0;
		if(more && !writing) {
			Enter();
			n = HostReady(from, 0) ? HostRead(from, write->data, sizeof(write->data)) : -2;
			Leave();
			if(n > 0) SendPacket(write, n);
			if(n > 0) writing = busy = 1;
			else if(n != -2) more = 0;
		}
		if(!busy) D_Delay(&iDOS, 1);
	}
	Enter();
	HostClose(from);
	if(to >= 0) HostClose(to);
	n = HostWait(child);
	Leave();
	E_DeleteMsgPort(&iExec, write->packet.dp_Port);
	Release(write);
	// (the packet for input may still wait for some, so it stays)
	if(to >= 0) return n;
	E_DeleteMsgPort(&iExec, read->packet.dp_Port);
	Release(read);
	return n;
}

/* (a lock of the file is enough) */
static BPTR D_LoadSeg(struct DOSIFace *Self, CONST_STRPTR name) { return D_Lock(Self, name, SHARED_LOCK); }

static LONG D_UnLoadSeg(struct DOSIFace *Self, BPTR list) {
	D_UnLock(Self, list);
	return DOSTRUE;
}

static LONG D_RunCommand(struct DOSIFace *Self, BPTR program, ULONG stack, CONST_STRPTR args, LONG length) {
	return RunHost(((struct HostLock *)BADDR(program))->path, (const char *)args, current->pr.pr_CIS, current->pr.pr_COS);
}

static struct Segment *D_FindSegment(struct DOSIFace *Self, CONST_STRPTR name, struct Segment *start, LONG system) { return NULL; }

static VARARGS68K LONG D_SystemTags(struct DOSIFace *Self, CONST_STRPTR command, ...) {
	const char *p = (const char *)command;
	char name[1024], line[1024], *n = name, stop = *p == '"' ? *p++ : ' ';
	BPTR in = 0, out = 0, program;
	LONG result;
	TAGS(command);

	for(; tags->ti_Tag; tags++) {
		if(tags->ti_Tag == SYS_Input) in = tags->ti_Data;
		if(tags->ti_Tag == SYS_Output) out = tags->ti_Data;
	}
	while(*p && *p != stop) *n++ = *p++;
	*n = 0;
	if(*p) p++;
	while(*p == ' ') p++;
	strcpy(line, p);
	strcat(line, "\n");
	program = D_LoadSeg(Self, (CONST_STRPTR)name);
	if(!program) return -1;
	result = RunHost(((struct HostLock *)BADDR(program))->path, line, in, out);
	D_UnLoadSeg(Self, program);
	return result;
}

static APTR D_AllocDosObject(struct DOSIFace *Self, ULONG type, const struct TagItem *tags) {
	if(type == DOS_FIB) return Allocate(sizeof(struct FileInfoBlock), 16, 1);
	if(type == DOS_FILEHANDLE) return BADDR(NewFile(-1, ""));
	Message("os4run: AllocDosObject(%ld)\n", type);
	return NULL;
}

static void D_FreeDosObject(struct DOSIFace *Self, ULONG type, APTR object) { Release(object); }

/* A new task begins and ends here */
static void Begin(void) {
	struct Proc **p;
	int code;

	Leave();
	code = current->entry(current->args, strlen(current->args), &execBase);
	if(current->pr.pr_ExitCode) ((void (*)(int32, int32))current->pr.pr_ExitCode)(code, current->pr.pr_ExitData);
	if(current->closeInput) D_Close(&iDOS, current->pr.pr_CIS);
	else if(current->pr.pr_CIS) D_FFlush(&iDOS, current->pr.pr_CIS);
	if(current->closeOutput) D_Close(&iDOS, current->pr.pr_COS);
	else if(current->pr.pr_COS) D_FFlush(&iDOS, current->pr.pr_COS);
	Enter();
	// (a thread of Java can have the name "main" as well)
	if(current == firstProc) HostExit(code);
	D_UnLock(&iDOS, current->pr.pr_CurrentDir);
	Release(BADDR(current->pr.pr_CLI));
	for(p = &procs; *p != current; p = &(*p)->next) ;
	*p = current->next;
	current->next = NULL;
	if(dead) {
		HostFree(dead->stack);
		HostFreeContext(dead->context);
		HostFree(dead);
	}
	dead = current;
	// (it is not in the list any more, so nobody comes back here)
	Block(WAIT_SIGNAL);
}

static struct Process *NewProcess(const struct TagItem *tags) {
	struct Proc *p = Allocate(sizeof(*p), 16, 1), **last;
	struct Task *t = &p->pr.pr_Task;
	int cli = 0;

	if(!p) return NULL;
	p->stackSize = 65536;
	p->args = "";
	strcpy(p->name, "New Process");
	if(current) {
		t->tc_Node.ln_Pri = current->pr.pr_Task.tc_Node.ln_Pri;
		p->pr.pr_CurrentDir = D_DupLock(&iDOS, current->pr.pr_CurrentDir);
		p->pr.pr_ProgramDir = current->pr.pr_ProgramDir;
	}
	for(; tags->ti_Tag; tags++) switch(tags->ti_Tag) {
	case NP_Entry: p->entry = (int (*)(char *, int, void *))tags->ti_Data; break;
	case NP_Name:
	case NP_CommandName: strncpy(p->name, (char *)tags->ti_Data, sizeof(p->name) - 1); break;
	case NP_StackSize: p->stackSize = (tags->ti_Data + 15) & ~15; break;
	case NP_Priority: t->tc_Node.ln_Pri = tags->ti_Data; break;
	case NP_Input: p->pr.pr_CIS = tags->ti_Data; break;
	case NP_Output: p->pr.pr_COS = tags->ti_Data; break;
	case NP_CloseInput: p->closeInput = tags->ti_Data != 0; break;
	case NP_CloseOutput: p->closeOutput = tags->ti_Data != 0; break;
	case NP_CurrentDir: D_UnLock(&iDOS, p->pr.pr_CurrentDir); p->pr.pr_CurrentDir = tags->ti_Data; break;
	case NP_Cli: cli = tags->ti_Data; break;
	case NP_ExitCode: p->pr.pr_ExitCode = (VOID (*)())tags->ti_Data; break;
	case NP_ExitData: p->pr.pr_ExitData = tags->ti_Data; break;
	case NP_UserData: t->tc_UserData = (APTR)tags->ti_Data; break;
	default: Message("os4run: CreateNewProc() ignores the tag %08lx\n", tags->ti_Tag);
	}
	p->stack = Allocate(p->stackSize, 16, 0);
	if(!p->stack) {
		Release(p);
		return NULL;
	}
	if(!p->pr.pr_CIS) {
		p->pr.pr_CIS = D_Open(&iDOS, (CONST_STRPTR)"NIL:", MODE_OLDFILE);
		p->closeInput = 1;
	}
	if(!p->pr.pr_COS) {
		p->pr.pr_COS = D_Open(&iDOS, (CONST_STRPTR)"NIL:", MODE_NEWFILE);
		p->closeOutput = 1;
	}
	if(cli) {
		p->pr.pr_CLI = MKBADDR(Allocate(sizeof(struct CommandLineInterface), 16, 1));
		p->pr.pr_CliNum = ++cliNumber;
	}
	t->tc_Node.ln_Type = NT_PROCESS;
	t->tc_Node.ln_Name = p->name;
	t->tc_SPLower = p->stack;
	t->tc_SPUpper = (char *)p->stack + p->stackSize;
	t->tc_State = TS_READY;
	t->tc_SigAlloc = 0xffff;
	List_New(&t->tc_MemEntry);
	List_New((struct List *)&p->pr.pr_LocalVars);
	p->pr.pr_StackSize = p->stackSize;
	p->pr.pr_MsgPort.mp_Node.ln_Type = NT_MSGPORT;
	p->pr.pr_MsgPort.mp_SigBit = SIGB_DOS;
	p->pr.pr_MsgPort.mp_SigTask = t;
	List_New(&p->pr.pr_MsgPort.mp_MsgList);
	p->nest = 1;
	Enter();
	p->context = HostContext(Begin, p->stack, p->stackSize);
	for(last = &procs; *last; last = &(*last)->next) ;
	*last = p;
	pending = 1;
	if(current) Leave();
	return &p->pr;
}

static struct Process *D_CreateNewProc(struct DOSIFace *Self, const struct TagItem *tags) { return NewProcess(tags); }

static VARARGS68K struct Process *D_CreateNewProcTags(struct DOSIFace *Self, ...) {
	TAGS(Self);
	return NewProcess(tags);
}

/* --- utility.library --- */

static struct TagItem *U_NextTagItem(struct UtilityIFace *Self, struct TagItem **tags) {
	struct TagItem *tag = *tags;

	for(; tag; tag++) switch(tag->ti_Tag) {
	case TAG_DONE: return *tags = NULL;
	case TAG_IGNORE: break;
	case TAG_SKIP: tag += tag->ti_Data; break;
	case TAG_MORE: tag = (struct TagItem *)tag->ti_Data - 1; break;
	default: *tags = tag + 1; return tag;
	}
	return NULL;
}

static struct TagItem *U_FindTagItem(struct UtilityIFace *Self, Tag tag, const struct TagItem *tags) {
	struct TagItem *next = (struct TagItem *)tags, *item;

	while((item = U_NextTagItem(Self, &next))) if(item->ti_Tag == tag) return item;
	return NULL;
}

static ULONG U_GetTagData(struct UtilityIFace *Self, Tag tag, ULONG value, const struct TagItem *tags) {
	struct TagItem *item = U_FindTagItem(Self, tag, tags);

	return item ? item->ti_Data : value;
}

static UBYTE Lower(UBYTE c) { return (c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7) ? c + 32 : c; }

static LONG U_Strnicmp(struct UtilityIFace *Self, CONST_STRPTR a, CONST_STRPTR b, LONG length) {
	const UBYTE *p = (const UBYTE *)a, *q = (const UBYTE *)b;

	for(; length > 0; length--, p++, q++) {
		int d = Lower(*p) - Lower(*q);

		if(d || !*p) return d;
	}
	return 0;
}

static LONG U_Stricmp(struct UtilityIFace *Self, CONST_STRPTR a, CONST_STRPTR b) { return U_Strnicmp(Self, a, b, 0x7fffffff); }

/* Seconds since 1978 */
static void U_Amiga2Date(struct UtilityIFace *Self, ULONG seconds, struct ClockData *date) {
	static const UBYTE lengths[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	ULONG days = seconds / 86400, year = 1978, month = 0, length;

	date->sec = seconds % 60;
	date->min = seconds / 60 % 60;
	date->hour = seconds / 3600 % 24;
	date->wday = days % 7;	/* 1978 began on a Sunday */
#define LEAP(y) ((y) % 4 == 0 && ((y) % 100 || (y) % 400 == 0))
	while(days >= (length = 365 + LEAP(year))) days -= length, year++;
	while(days >= (length = lengths[month] + (month == 1 && LEAP(year)))) days -= length, month++;
	date->year = year;
	date->month = month + 1;
	date->mday = days + 1;
}

/* --- bsdsocket.library --- */

static LONG NetDone(struct SocketIFace *Self, int rc) {
	Leave();
	if(rc >= 0) return rc;
	*((struct SocketBase *)Self->Data.LibBase)->error = -rc;
	return -1;
}

static LONG NetAt(struct SocketIFace *Self, int what, LONG s, void *data, LONG length, LONG flags, struct sockaddr *name, int fill) {
	struct sockaddr_in *in = (struct sockaddr_in *)name;
	struct HostAddress a = { 0, 0 };
	int rc;

	if(in && !fill) {
		a.address = in->sin_addr.s_addr;
		a.port = in->sin_port;
	}
	Enter();
	rc = HostNet(what, s, data, length, flags, in ? &a : NULL);
	if(rc >= 0 && in && fill) {
		memset(in, 0, sizeof(*in));
		in->sin_len = sizeof(*in);
		in->sin_family = AF_INET;
		in->sin_addr.s_addr = a.address;
		in->sin_port = a.port;
	}
	return NetDone(Self, rc);
}

static LONG S_socket(struct SocketIFace *Self, LONG domain, LONG type, LONG protocol) {
	Enter();
	return NetDone(Self, HostSocket(type == SOCK_STREAM));
}
static LONG S_CloseSocket(struct SocketIFace *Self, LONG s) { Enter(); HostClose(s); return NetDone(Self, 0); }
static LONG S_bind(struct SocketIFace *Self, LONG s, struct sockaddr *name, socklen_t size) { return NetAt(Self, HOST_BIND, s, NULL, 0, 0, name, 0); }
static LONG S_connect(struct SocketIFace *Self, LONG s, struct sockaddr *name, socklen_t size) { return NetAt(Self, HOST_CONNECT, s, NULL, 0, 0, name, 0); }
static LONG S_listen(struct SocketIFace *Self, LONG s, LONG backlog) { return NetAt(Self, HOST_LISTEN, s, NULL, 0, backlog, NULL, 0); }
static LONG S_accept(struct SocketIFace *Self, LONG s, struct sockaddr *name, socklen_t *size) { return NetAt(Self, HOST_ACCEPT, s, NULL, 0, 0, name, 1); }
static LONG S_send(struct SocketIFace *Self, LONG s, APTR data, LONG length, LONG flags) { return NetAt(Self, HOST_SEND, s, data, length, flags, NULL, 0); }
static LONG S_sendto(struct SocketIFace *Self, LONG s, APTR data, LONG length, LONG flags, struct sockaddr *name, socklen_t size) { return NetAt(Self, HOST_SEND, s, data, length, flags, name, 0); }
static LONG S_recv(struct SocketIFace *Self, LONG s, APTR data, LONG length, LONG flags) { return NetAt(Self, HOST_RECEIVE, s, data, length, flags & MSG_PEEK, NULL, 0); }
static LONG S_recvfrom(struct SocketIFace *Self, LONG s, APTR data, LONG length, LONG flags, struct sockaddr *name, socklen_t *size) { return NetAt(Self, HOST_RECEIVE, s, data, length, flags & MSG_PEEK, name, 1); }
static LONG S_shutdown(struct SocketIFace *Self, LONG s, LONG how) { return NetAt(Self, HOST_SHUTDOWN, s, NULL, 0, how, NULL, 0); }
static LONG S_getsockname(struct SocketIFace *Self, LONG s, struct sockaddr *name, socklen_t *size) { return NetAt(Self, HOST_OWN_NAME, s, NULL, 0, 0, name, 1); }
static LONG S_getpeername(struct SocketIFace *Self, LONG s, struct sockaddr *name, socklen_t *size) { return NetAt(Self, HOST_OTHER_NAME, s, NULL, 0, 0, name, 1); }

static LONG S_setsockopt(struct SocketIFace *Self, LONG s, LONG level, LONG option, APTR data, socklen_t length) {
	unsigned int size = length;

	Enter();
	return NetDone(Self, HostOption(s, level, option, data, &size, 1));
}

static LONG S_getsockopt(struct SocketIFace *Self, LONG s, LONG level, LONG option, APTR data, socklen_t *length) {
	unsigned int size = *length;
	int rc;

	Enter();
	rc = HostOption(s, level, option, data, &size, 0);
	*length = size;
	return NetDone(Self, rc);
}

static LONG S_IoctlSocket(struct SocketIFace *Self, LONG s, ULONG what, APTR value) {
	LONG rc = NetAt(Self, what == FIONREAD ? HOST_AVAILABLE : HOST_NO_WAITING, s, NULL, 0, 0, NULL, 0);

	if(rc >= 0 && what == FIONREAD) *(LONG *)value = rc;
	return rc < 0 ? rc : 0;
}

static LONG S_WaitSelect(struct SocketIFace *Self, LONG count, APTR read, APTR write, APTR except, struct timeval *time, ULONG *signals) {
	APTR sets[3] = { read, write, except };
	ULONG wanted[3][8], *w = (ULONG *)time, s, m, endS = 0, endM = 0, got = 0;
	LONG bytes = (count + 31) / 32 * 4, rc = 0;
	struct Task *t = &current->pr.pr_Task;
	int i;

	Enter();
	for(i = 0; i < 3; i++) if(sets[i]) memcpy(wanted[i], sets[i], bytes);
	if(w) {
		HostClock((unsigned int *)&endS, (unsigned int *)&endM);
		endM += w[1];
		endS += w[0] + endM / 1000000;
		endM %= 1000000;
	}
	for(;;) {
		for(i = 0; i < 3; i++) if(sets[i]) memcpy(sets[i], wanted[i], bytes);
		rc = HostSelect(count, sets[0], sets[1], sets[2]);
		if(signals) {
			got = t->tc_SigRecvd & *signals;
			t->tc_SigRecvd &= ~got;
		}
		if(rc || got) break;
		HostClock((unsigned int *)&s, (unsigned int *)&m);
		if(w && !Later(endS, endM, s, m)) break;
		Sleep(300);
	}
	if(signals) *signals = got;
	if(rc <= 0) for(i = 0; i < 3; i++) if(sets[i]) memset(sets[i], 0, bytes);
	return NetDone(Self, rc);
}

static VARARGS68K LONG S_SocketBaseTags(struct SocketIFace *Self, ...) {
	struct SocketBase *b = (struct SocketBase *)Self->Data.LibBase;
	int i;
	TAGS(Self);

	for(i = 0; tags[i].ti_Tag; i++) switch(tags[i].ti_Tag) {
	case SBTM_SETVAL(SBTC_ERRNOPTR(4)): b->error = (LONG *)tags[i].ti_Data; break;
	case SBTM_SETVAL(SBTC_BREAKMASK): b->breaks = tags[i].ti_Data; break;
	default: Message("os4run: SocketBaseTags() ignores %08lx\n", tags[i].ti_Tag);
	}
	return 0;
}

static struct hostent *Entry(unsigned int address, const char *name) {
	static struct hostent entry;
	static unsigned int found;
	static char *list[2], text[256];

	if(!address) return NULL;
	found = address;
	strncpy(text, name, sizeof(text) - 1);
	list[0] = (char *)&found;
	entry.h_name = text;
	entry.h_aliases = list + 1;
	entry.h_addrtype = AF_INET;
	entry.h_length = 4;
	entry.h_addr_list = list;
	return &entry;
}

static struct hostent *S_gethostbyname(struct SocketIFace *Self, STRPTR name) {
	struct hostent *entry;

	Enter();
	entry = Entry(HostLookUp((const char *)name), (const char *)name);
	Leave();
	return entry;
}

static struct hostent *S_gethostbyaddr(struct SocketIFace *Self, STRPTR address, LONG length, LONG type) {
	return *(ULONG *)address == 0x7f000001 ? Entry(0x7f000001, "localhost") : NULL;
}

static LONG S_gethostname(struct SocketIFace *Self, STRPTR to, LONG size) { return HostName((char *)to, size); }
static in_addr_t S_gethostid(struct SocketIFace *Self) {
	char name[256];

	return HostName(name, sizeof(name)) ? 0 : HostLookUp(name);
}

/* --- the start --- */

static void AddAssign(const char *name, int length, const char *path) {
	int i;

	for(i = 0; assigns[i].name[0]; i++) ;
	memcpy(assigns[i].name, name, length);
	strcpy(assigns[i].path, path);
}

void *SystemBase(void) { return &execBase; }

void SystemInit(void) {
	const char *text;
	int i;

	for(i = 0; known[i].base; i++) FillInterface(i);
	execBase.MainInterface = (struct Interface *)&iExec;
	List_New(&timers);
	List_New(&ports);
	List_New(&execBase.LibList);
	List_New(&execBase.DeviceList);
	List_New(&execBase.PortList);
	List_New(&execBase.ResourceList);
	List_New(&execBase.SemaphoreList);

#define X(name) SET(iExec, E, name)
	X(AllocMem); X(FreeMem); X(FreeVec); X(AllocVecTagList); X(AllocVecTags); X(CreatePool); X(AllocPooled); X(FreePooled);
	X(DeletePool); X(AvailMem); X(CopyMem); X(NewList); X(AddTail); X(AddHead); X(Remove); X(RemHead); X(RemTail); X(FindName);
	X(Forbid); X(Permit); X(FindTask); X(SetTaskPri); X(SetSignal); X(Wait); X(Signal); X(AllocSignal); X(FreeSignal);
	X(CreateMsgPort); X(DeleteMsgPort); X(AddPort); X(FindPort); X(PutMsg); X(GetMsg); X(ReplyMsg); X(WaitPort);
	X(InitSemaphore); X(AttemptSemaphore); X(ObtainSemaphore); X(ObtainSemaphoreShared); X(ReleaseSemaphore);
	X(OpenLibrary); X(CloseLibrary); X(GetInterface); X(DropInterface); X(FindResident);
	X(CreateIORequest); X(DeleteIORequest); X(OpenDevice); X(CloseDevice); X(BeginIO); X(SendIO); X(CheckIO); X(WaitIO); X(DoIO); X(AbortIO);
	X(DebugPrintF); X(GetCPUInfoTags);
	iExec.AllocVec = (void *)E_AllocMem;
	iExec.CopyMemQuick = (void *)E_CopyMem;
	iExec.Disable = (void *)E_Forbid;
	iExec.Enable = (void *)E_Permit;
	iExec.RemPort = (void *)E_Remove;
#undef X
#define X(name) SET(iDOS, D, name)
	X(Lock); X(UnLock); X(DupLock); X(SameLock); X(ParentDir); X(NameFromLock); X(Open); X(Close); X(Read); X(Write); X(FFlush); X(FWrite);
	X(FPutC); X(FPuts); X(FGetC); X(Printf); X(FPrintf); X(PrintFault); X(IsInteractive); X(WaitForChar); X(LockRecord); X(UnLockRecord);
	X(Input); X(Output); X(ErrorOutput); X(IoErr); X(SetIoErr); X(Fault); X(Delete); X(CreateDir); X(Rename); X(SetDate); X(SetProtection); X(DateStamp);
	X(Delay); X(AddPart); X(FilePart); X(GetVar); X(SetVar); X(GetProgramDir); X(GetCurrentDir); X(SetProgramDir); X(SetCurrentDir); X(Cli);
	X(GetCliProgramName); X(SetCliProgramName); X(GetArgStr); X(SetProcWindow); X(MaxCli); X(FindCliProc); X(Info); X(LockDosList); X(NextDosEntry); X(UnLockDosList);
	X(LoadSeg); X(UnLoadSeg); X(RunCommand); X(ReplyPkt); X(FindSegment); X(SystemTags); X(AllocDosObject); X(FreeDosObject); X(CreateNewProc); X(CreateNewProcTags);
	iDOS.CreateNewProcTagList = (void *)D_CreateNewProc;
	iDOS.OBSOLETESeek = (void *)D_Seek;
	iDOS.OBSOLETESetFileSize = (void *)D_SetFileSize;
	iDOS.OBSOLETEExamine = (void *)D_Examine;
	iDOS.OBSOLETEExNext = (void *)D_ExNext;
	iDOS.OBSOLETEExamineFH = (void *)D_ExamineFH;
#undef X
#define X(name) SET(iUtility, U, name)
	X(Amiga2Date); X(NextTagItem); X(FindTagItem); X(GetTagData); X(Stricmp); X(Strnicmp);
#undef X
#define X(name) SET(iSocket, S, name)
	X(socket); X(CloseSocket); X(bind); X(connect); X(listen); X(accept); X(send); X(sendto); X(recv); X(recvfrom); X(shutdown);
	X(getsockname); X(getpeername); X(setsockopt); X(getsockopt); X(IoctlSocket); X(WaitSelect); X(SocketBaseTags);
	X(gethostbyname); X(gethostbyaddr); X(gethostname); X(gethostid);
#undef X
	SET(iTimer, T, ReadEClock);
	SET(iTimer, T, GetSysTime);
	SET(iDebug, D, ReadTaskContext);

	WindowsInit();
	inputFile = HostGetenv("OS4RUN_INPUT");

	debug = HostGetenv("OS4RUN_DEBUG") != NULL;
	if((text = HostGetenv("OS4RUN_MEM"))) {
		for(memoryLimit = 0; *text; text++) memoryLimit = memoryLimit * 10 + *text - '0';
		memoryLimit <<= 20;
	}
	AddAssign("ROOT", 4, "/");
	AddAssign("SYS", 3, hostRoot);
	AddAssign("T", 1, "/tmp");
	AddAssign("RAM", 3, "/tmp");
	// OS4RUN_ASSIGN=name=path,name=path
	for(text = HostGetenv("OS4RUN_ASSIGN"); text && *text; ) {
		const char *equal = strchr(text, '='), *end = strchr(text, ',');
		char path[1024];

		if(!equal) break;
		if(!end) end = text + strlen(text);
		memcpy(path, equal + 1, end - equal - 1);
		path[end - equal - 1] = 0;
		AddAssign(text, equal - text, path);
		text = *end ? end + 1 : end;
	}
}

int SystemRun(int (*entry)(char *, int, void *), const char *program, char *args) {
	struct TagItem tags[] = {
		{ NP_Entry, (ULONG)entry }, { NP_Name, (ULONG)"main" }, { NP_StackSize, 524288 }, { NP_Cli, 1 }, { TAG_DONE, 0 }
	};
	static struct Proc start;
	struct Proc *p;
	char path[1024], *slash;

	// (Error() needs one)
	start.context = HostContext(NULL, NULL, 0);
	current = &start;
	nest = 1;
	p = (struct Proc *)NewProcess(tags);
	D_Close(&iDOS, p->pr.pr_CIS);
	D_Close(&iDOS, p->pr.pr_COS);
	p->pr.pr_CIS = NewFile(0, "*");
	p->pr.pr_COS = NewFile(1, "*");
	p->pr.pr_CES = 0;
	p->closeInput = 0;
	p->closeOutput = 0;
	p->args = args;
	strcpy(path, program);
	slash = strrchr(path, '/');
	strcpy(p->program, slash + 1);
	*slash = 0;
	p->pr.pr_ProgramDir = NewLock(path);
	p->pr.pr_CurrentDir = NewLock(HostGetenv("OS4RUN_DIR") ? HostGetenv("OS4RUN_DIR") : hostRoot);
	if(inputFile) OpenScreen();
	HostTicks(OnTick);
	start.state = WAIT_SIGNAL;
	current = NULL;
	current = firstProc = p;
	nest = p->nest;
	HostSwitch(NULL, p->context);
	return 0;
}
