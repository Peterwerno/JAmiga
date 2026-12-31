/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * The Linux side of ci/os4run: loads the program, files, memory, tasks. */
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include <dirent.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#include "emu.h"

char *hostRoot;
static unsigned int used;
static struct timespec started;

void *HostAlloc(unsigned int size, unsigned int align) {
	void *memory = memalign(align < 16 ? 16 : align, size ? size : 1);

	if(memory) used += malloc_usable_size(memory);
	return memory;
}

void HostFree(void *memory) {
	used -= malloc_usable_size(memory);
	// (finds memory that is used after that)
	memset(memory, 0xdb, malloc_usable_size(memory));
	free(memory);
}

void *HostAllocCode(unsigned int size) {
	void *memory = mmap(NULL, size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

	return memory == MAP_FAILED ? NULL : memory;
}

/* MEMF_EXECUTABLE: the pages may run code. Other memory may not, as on OS 4 */
void HostExecutable(void *memory, unsigned int size) {
	unsigned long start = (unsigned long)memory & -4096;

	mprotect((void *)start, (unsigned long)memory + size - start, PROT_READ | PROT_WRITE | PROT_EXEC);
}

unsigned int HostUsed(void) { return used; }

int HostOpen(const char *path, int mode) {
	static const int flags[] = { O_RDONLY, O_RDWR | O_CREAT | O_TRUNC, O_RDWR, O_RDWR | O_CREAT };
	int fd = open(path, flags[mode], 0644);

	if(fd < 0 && mode == 2) fd = open(path, O_RDONLY);
	return fd;
}

int HostRead(int fd, void *to, int length) {
	int n;

	do n = read(fd, to, length); while(n < 0 && errno == EINTR);
	return n;
}

int HostWrite(int fd, const void *from, int length) {
	int n, done = 0;

	while(done < length) {
		n = write(fd, (const char *)from + done, length - done);
		if(n < 0 && errno == EINTR) continue;
		if(n <= 0) return -1;
		done += n;
	}
	return done;
}

int HostSeek(int fd, int offset, int whence) { return lseek(fd, offset, whence); }
int HostTruncate(int fd, int size) { return ftruncate(fd, size); }
void HostClose(int fd) { close(fd); }
int HostTty(int fd) { return isatty(fd); }

int HostReady(int fd, int micro) {
	struct pollfd p = { fd, POLLIN, 0 };

	return poll(&p, 1, micro / 1000) > 0;
}

static unsigned int Local(time_t t) {
	struct tm tm;

	localtime_r(&t, &tm);
	return t + tm.tm_gmtoff;
}

static int Copy(int rc, struct stat *s, struct HostStat *to) {
	if(rc) return -1;
	to->directory = S_ISDIR(s->st_mode);
	to->size = to->directory ? 0 : s->st_size;
	to->seconds = Local(s->st_mtime);
	to->writable = (s->st_mode & 0200) != 0;
	return 0;
}

int HostStat(const char *path, struct HostStat *to) {
	struct stat s;

	return Copy(stat(path, &s), &s, to);
}

int HostStatFd(int fd, struct HostStat *to) {
	struct stat s;

	return Copy(fstat(fd, &s), &s, to);
}

void *HostOpenDir(const char *path) { return opendir(path); }

const char *HostNextDir(void *dir) {
	struct dirent *d;

	while((d = readdir(dir))) if(strcmp(d->d_name, ".") && strcmp(d->d_name, "..")) return d->d_name;
	return NULL;
}

void HostCloseDir(void *dir) { closedir(dir); }
int HostMakeDir(const char *path) { return mkdir(path, 0755); }

/* Does this program have the file open? AmigaDOS does not delete it then */
int HostIsOpen(const char *path) {
	struct stat wanted, s;
	char name[40];
	int fd, found = 0;

	if(stat(path, &wanted) || !S_ISREG(wanted.st_mode)) return 0;
	for(fd = 0; fd < 1024 && !found; fd++) {
		sprintf(name, "/proc/self/fd/%d", fd);
		found = !stat(name, &s) && s.st_dev == wanted.st_dev && s.st_ino == wanted.st_ino;
	}
	return found;
}

int HostRemove(const char *path) { return remove(path); }
int HostRename(const char *from, const char *to) { return rename(from, to); }

int HostTouch(const char *path, unsigned int seconds) {
	time_t t = (time_t)seconds - (Local(0));
	struct timespec times[2];

	// (once more, for summer time)
	t = (time_t)seconds - ((long)Local(t) - (long)t);
	times[0].tv_sec = times[1].tv_sec = t;
	times[0].tv_nsec = times[1].tv_nsec = 0;
	return utimensat(AT_FDCWD, path, times, 0);
}

/* args: one after the other */
int HostFormat(char *to, int size, const char *format, void *args) {
	va_list list;

	list[0].gpr = list[0].fpr = 8;
	list[0].overflow_arg_area = args;
	list[0].reg_save_area = NULL;
	return vsnprintf(to, size, format, list);
}

const char *HostGetenv(const char *name) { return getenv(name); }

void HostSetenv(const char *name, const char *value) {
	if(value) setenv(name, value, 1);
	else unsetenv(name);
}

void HostTime(unsigned int *seconds, unsigned int *micro) {
	struct timeval t;

	gettimeofday(&t, NULL);
	*seconds = Local(t.tv_sec);
	*micro = t.tv_usec;
}

void HostClock(unsigned int *seconds, unsigned int *micro) {
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	t.tv_sec -= started.tv_sec;
	t.tv_nsec -= started.tv_nsec;
	if(t.tv_nsec < 0) {
		t.tv_nsec += 1000000000;
		t.tv_sec--;
	}
	*seconds = t.tv_sec;
	*micro = t.tv_nsec / 1000;
}

void HostIdle(unsigned int micro) {
	struct timespec t = { micro / 1000000, (micro % 1000000) * 1000 };

	nanosleep(&t, NULL);
}

void HostExit(int code) {
	fflush(NULL);
	_exit(code);
}

/* --- tasks --- */

void *HostContext(void (*entry)(void), void *stack, unsigned int size) {
	ucontext_t *context = calloc(1, sizeof(*context));

	if(!entry) return context;
	getcontext(context);
	context->uc_stack.ss_sp = stack;
	context->uc_stack.ss_size = size;
	context->uc_link = NULL;
	makecontext(context, entry, 0);
	return context;
}

void HostFreeContext(void *context) { free(context); }

void HostSwitch(void *from, void *to) {
	int error = errno;

	if(from) swapcontext(from, to);
	else setcontext(to);
	errno = error;
}

unsigned int *HostRegisters(void *context) {
	return (unsigned int *)((ucontext_t *)context)->uc_mcontext.uc_regs->gregs;
}

static void (*onTick)(void);

static void Tick(int number) { onTick(); }

void HostTicks(void (*tick)(void)) {
	struct sigaction action;
	const char *text = getenv("OS4RUN_TICK");
	int micro = text ? atoi(text) : 10000;
	struct itimerval timer = { { 0, micro }, { 0, micro } };

	onTick = tick;
	memset(&action, 0, sizeof(action));
	action.sa_handler = Tick;
	// (another tick meanwhile finds nest at 1. With a blocked signal in
	// swapcontext() qemu forgets the ticks)
	action.sa_flags = SA_RESTART | SA_NODEFER;
	sigaction(SIGALRM, &action, NULL);
	if(micro) setitimer(ITIMER_REAL, &timer, NULL);
}

/* --- the program --- */

/* Who called whom, from the stack */
void HostTrace(unsigned int *sp) {
	int i;

	for(i = 0; i < 24 && sp && !((unsigned int)sp & 3) && sp[0] > (unsigned int)sp && sp[0] < (unsigned int)sp + 0x100000; i++) {
		sp = (unsigned int *)sp[0];
		fprintf(stderr, " %08x", sp[1]);
	}
	fprintf(stderr, "\n");
}

/* Ctrl-C or the end of a time limit */
static void Terminated(int number) {
	SystemTasks();
	_exit(20);
}

static void Crash(int number, siginfo_t *info, void *data) {
	ucontext_t *context = data;
	unsigned long *r = (unsigned long *)context->uc_mcontext.uc_regs->gregs;
	int i;

	// SysBase is read from address 4; nothing else there may be used (lwz)
	if(number == SIGSEGV && info->si_addr == (void *)4 && *(unsigned int *)r[32] >> 26 == 32) {
		r[*(unsigned int *)r[32] >> 21 & 31] = (unsigned long)SystemBase();
		r[32] += 4;
		return;
	}
	fprintf(stderr, "\nos4run: signal %d at %08lx, address %p, lr %08lx\n", number, r[32], info->si_addr, r[36]);
	for(i = 0; i < 32; i++) fprintf(stderr, "%s%08lx", i & 7 ? " " : "\n", r[i]);
	fprintf(stderr, "\n\nCalled from (java.map):");
	HostTrace((unsigned int *)r[1]);
	_exit(20);
}

static void Fail(const char *text) {
	fprintf(stderr, "os4run: %s\n", text);
	exit(20);
}

int main(int argc, char *argv[]) {
	static char signalStack[65536];
	stack_t stack = { signalStack, 0, sizeof(signalStack) };
	struct sigaction action;
	Elf32_Ehdr header;
	Elf32_Phdr segment;
	char args[8192] = "", *p = args;
	int fd, i;

	if(argc < 2) Fail("os4run <program> <arguments>");
	fd = open(argv[1], O_RDONLY);
	if(fd < 0 || read(fd, &header, sizeof(header)) != sizeof(header) || memcmp(header.e_ident, ELFMAG, SELFMAG) ||
		header.e_machine != EM_PPC || header.e_type != ET_EXEC) Fail("this is no program for AmigaOS 4");
	for(i = 0; i < header.e_phnum; i++) {
		unsigned int start, end;

		if(pread(fd, &segment, sizeof(segment), header.e_phoff + i * header.e_phentsize) != sizeof(segment)) Fail("cannot read the program");
		if(segment.p_type != PT_LOAD) continue;
		start = segment.p_vaddr & ~0xfff;
		end = (segment.p_vaddr + segment.p_memsz + 0xfff) & ~0xfff;
		if(mmap((void *)start, end - start, PROT_READ | PROT_WRITE | PROT_EXEC,
			MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)start) Fail("no memory at the address of the program");
		if(pread(fd, (void *)segment.p_vaddr, segment.p_filesz, segment.p_offset) != segment.p_filesz) Fail("cannot read the program");
		__builtin___clear_cache((char *)start, (char *)end);
	}
	close(fd);
	for(i = 2; i < argc; i++) {
		int quote = !argv[i][0] || strpbrk(argv[i], " \t") != NULL;

		p += snprintf(p, args + sizeof(args) - 2 - p, "%s%s%s%s", i > 2 ? " " : "", quote ? "\"" : "", argv[i], quote ? "\"" : "");
	}
	strcpy(p, "\n");
	hostRoot = getcwd(NULL, 0);
	clock_gettime(CLOCK_MONOTONIC, &started);
	sigaltstack(&stack, NULL);
	memset(&action, 0, sizeof(action));
	action.sa_sigaction = Crash;
	action.sa_flags = SA_SIGINFO | SA_ONSTACK;
	sigaction(SIGSEGV, &action, NULL);
	sigaction(SIGBUS, &action, NULL);
	sigaction(SIGILL, &action, NULL);
	sigaction(SIGFPE, &action, NULL);
	signal(SIGTERM, Terminated);
	signal(SIGINT, Terminated);
	SystemInit();
	return SystemRun((void *)header.e_entry, realpath(argv[1], NULL), args);
}
