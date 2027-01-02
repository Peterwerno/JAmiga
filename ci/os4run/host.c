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
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#include "emu.h"

char *hostRoot;
static char *self;
static unsigned int used;
static struct timespec started;

/* OS4RUN_LEAKS=1: what the program has not freed at its end, added up by the
   functions that called for it (addresses: see java.debug) */
#define LEAK_CALLS 9
struct Leak { struct Leak *next; void *memory; unsigned int size, calls[LEAK_CALLS]; };
static struct Leak *leaks[65536];
static int leaksOn = -1;
#define LEAK_SLOT(memory) (((unsigned int)(memory) >> 4) & 65535)

static void LeakNew(void *memory, unsigned int size) {
	struct Leak *l = calloc(1, sizeof(*l)), **slot = &leaks[LEAK_SLOT(memory)];
	unsigned int *sp = __builtin_frame_address(0), *next;
	int i;

	l->memory = memory;
	l->size = size;
	for(i = -2; i < LEAK_CALLS; i++) {
		next = (unsigned int *)sp[0];
		if(next <= sp || next > sp + 0x40000 || !next[0]) break;
		sp = next;
		if(i >= 0) l->calls[i] = sp[1];
	}
	l->next = *slot;
	*slot = l;
}

static void LeakGone(void *memory) {
	struct Leak **l = &leaks[LEAK_SLOT(memory)], *old;

	while(*l && (*l)->memory != memory) l = &(*l)->next;
	if(!(old = *l)) return;
	*l = old->next;
	free(old);
}

static void LeakReport(void) {
	struct Leak *l, *m, *sum = NULL, *best;
	unsigned int all = 0;
	int i, n;

	for(i = 0; i < 65536; i++) for(l = leaks[i]; l; l = l->next) {
		all += l->size;
		for(m = sum; m && memcmp(m->calls, l->calls, sizeof(l->calls)); m = m->next) ;
		if(!m) {
			m = calloc(1, sizeof(*m));
			memcpy(m->calls, l->calls, sizeof(l->calls));
			m->next = sum;
			sum = m;
		}
		m->size += l->size;
		m->memory = (char *)m->memory + 1;	/* how many */
	}
	fprintf(stderr, "os4run: %u bytes not freed\n", all);
	for(n = 0; n < 30; n++) {
		for(best = NULL, m = sum; m; m = m->next) if(m->size && (!best || m->size > best->size)) best = m;
		if(!best) break;
		fprintf(stderr, "%9u in %6u:", best->size, (unsigned int)best->memory);
		for(i = 0; i < LEAK_CALLS; i++) fprintf(stderr, " %x", best->calls[i]);
		fprintf(stderr, "\n");
		best->size = 0;
	}
}

void *HostAlloc(unsigned int size, unsigned int align) {
	void *memory = memalign(align < 16 ? 16 : align, size ? size : 1);

	if(memory) used += malloc_usable_size(memory);
	if(leaksOn < 0) leaksOn = getenv("OS4RUN_LEAKS") != NULL;
	if(leaksOn && memory) LeakNew(memory, size);
	return memory;
}

void HostFree(void *memory) {
	if(leaksOn > 0) LeakGone(memory);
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
	if(leaksOn > 0) LeakReport();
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

/* OS4RUN_PROF=<file>: each tick adds 16 words, the PC, the LR and the callers
   from the stack (ci/os4run/prof.py) */
static FILE *profile;

static void Tick(int number, siginfo_t *info, void *data) {
	if(profile) {
		unsigned long *r = (unsigned long *)((ucontext_t *)data)->uc_mcontext.uc_regs->gregs;
		unsigned int words[16] = { r[32], r[36] }, *sp = (unsigned int *)r[1];
		int i, error = errno;

		for(i = 2; i < 16 && sp && !((unsigned int)sp & 3) && sp[0] > (unsigned int)sp && sp[0] < (unsigned int)sp + 0x100000; i++) {
			sp = (unsigned int *)sp[0];
			words[i] = sp[1];
		}
		if(write(fileno(profile), words, sizeof(words)) < 0) profile = NULL;
		errno = error;
	}
	onTick();
}

void HostTicks(void (*tick)(void)) {
	struct sigaction action;
	const char *text = getenv("OS4RUN_TICK");
	int micro = text ? atoi(text) : 10000;
	struct itimerval timer = { { 0, micro }, { 0, micro } };

	onTick = tick;
	memset(&action, 0, sizeof(action));
	if(getenv("OS4RUN_PROF")) profile = fopen(getenv("OS4RUN_PROF"), "w");
	unsetenv("OS4RUN_PROF");	// (not for the programs that it starts)
	action.sa_sigaction = Tick;
	// (another tick meanwhile finds nest at 1. With a blocked signal in
	// swapcontext() qemu forgets the ticks)
	action.sa_flags = SA_RESTART | SA_NODEFER | SA_SIGINFO;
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

int HostStart(const char *program, const char *args, const char *dir, int *to, int *from) {
	int in[2], out[2], child;
	sigset_t none;

	if(pipe2(in, O_CLOEXEC)) return -1;
	if(pipe2(out, O_CLOEXEC)) return -1;
	child = fork();
	if(!child) {
		dup2(in[0], 0);
		dup2(out[1], 1);
		setenv("OS4RUN_ARGS", args, 1);
		setenv("OS4RUN_DIR", dir, 1);
		unsetenv("OS4RUN_INPUT");
		sigemptyset(&none);
		sigprocmask(SIG_SETMASK, &none, NULL);
		execlp("qemu-ppc-static", "qemu-ppc-static", self, program, NULL);
		execl(self, self, program, NULL);
		_exit(20);
	}
	close(in[0]);
	close(out[1]);
	*to = in[1];
	*from = out[0];
	signal(SIGPIPE, SIG_IGN);
	return child;
}

void HostBreak(int child) { kill(child, SIGTERM); }

int HostWait(int child) {
	int status = 0;

	while(waitpid(child, &status, 0) < 0 && errno == EINTR) ;
	return WIFEXITED(status) ? WEXITSTATUS(status) : 20;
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
	if(getenv("OS4RUN_ARGS")) {
		// (from HostStart(), with the quotes of AmigaDOS)
		snprintf(args, sizeof(args), "%s", getenv("OS4RUN_ARGS"));
		unsetenv("OS4RUN_ARGS");
	}
	self = realpath(argv[0], NULL);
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

/* --- sockets: errors, options and addresses are those of 4.4BSD outside --- */

/* 0 or more, or minus the number of the error */
static int NetResult(int rc) {
	static const short codes[][2] = {
		{ EAGAIN, 35 }, { EINPROGRESS, 36 }, { EALREADY, 37 }, { ENOTSOCK, 38 }, { EMSGSIZE, 40 }, { ENOPROTOOPT, 42 }, { EOPNOTSUPP, 45 },
		{ EAFNOSUPPORT, 47 }, { EADDRINUSE, 48 }, { EADDRNOTAVAIL, 49 }, { ENETDOWN, 50 }, { ENETUNREACH, 51 }, { ECONNABORTED, 53 },
		{ ECONNRESET, 54 }, { ENOBUFS, 55 }, { EISCONN, 56 }, { ENOTCONN, 57 }, { ETIMEDOUT, 60 }, { ECONNREFUSED, 61 }, { EHOSTUNREACH, 65 },
	};
	unsigned int i;

	if(rc >= 0) return rc;
	for(i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) if(codes[i][0] == errno) return -codes[i][1];
	return -errno;
}

int HostSocket(int stream) { return NetResult(socket(AF_INET, (stream ? SOCK_STREAM : SOCK_DGRAM) | SOCK_CLOEXEC, 0)); }

int HostNet(int what, int fd, void *data, int length, int flags, struct HostAddress *address) {
	struct sockaddr_in name;
	socklen_t size = sizeof(name);
	struct sockaddr *n = (struct sockaddr *)&name;
	static char unknown[1024];	/* like BSD: a UDP socket forgets its address with its connection */
	int rc = -1, on = 1;

	memset(&name, 0, sizeof(name));
	name.sin_family = AF_INET;
	if(address) {
		name.sin_port = address->port;
		name.sin_addr.s_addr = address->address;
	}
	switch(what) {
	case HOST_BIND: rc = bind(fd, n, size); unknown[fd] = 0; break;
	case HOST_CONNECT:
		// (BSD ends the connection of a UDP socket so)
		if(!address->port && !address->address) name.sin_family = AF_UNSPEC;
		unknown[fd] = name.sin_family == AF_UNSPEC;
		rc = connect(fd, n, size);
		break;
	case HOST_LISTEN: rc = listen(fd, flags); break;
	case HOST_ACCEPT: rc = accept4(fd, n, &size, SOCK_CLOEXEC); break;
	case HOST_SEND: rc = address ? sendto(fd, data, length, MSG_NOSIGNAL, n, size) : send(fd, data, length, MSG_NOSIGNAL); break;
	case HOST_RECEIVE: rc = recvfrom(fd, data, length, flags ? MSG_PEEK : 0, n, &size); break;
	case HOST_SHUTDOWN:
		// (after that BSD does not let the socket of a server do anything)
		size = sizeof(on);
		if(!getsockopt(fd, SOL_SOCKET, SO_ACCEPTCONN, &on, &size) && on) flags = SHUT_RDWR;
		rc = shutdown(fd, flags);
		break;
	case HOST_OWN_NAME:
		rc = getsockname(fd, n, &size);
		if(unknown[fd]) name.sin_addr.s_addr = 0;
		break;
	case HOST_OTHER_NAME: rc = getpeername(fd, n, &size); break;
	case HOST_NO_WAITING: rc = ioctl(fd, FIONBIO, &on); unknown[fd] = 0; break;
	case HOST_AVAILABLE: rc = ioctl(fd, FIONREAD, &on); if(!rc) rc = on; break;
	}
	rc = NetResult(rc);
	if(rc >= 0 && address) {
		address->port = name.sin_port;
		address->address = name.sin_addr.s_addr;
	}
	return rc;
}

int HostOption(int fd, int level, int option, void *data, unsigned int *size, int set) {
	static const short options[][4] = {	/* BSD, Linux */
		{ 0xffff, 0x0004, SOL_SOCKET, SO_REUSEADDR }, { 0xffff, 0x0008, SOL_SOCKET, SO_KEEPALIVE }, { 0xffff, 0x0020, SOL_SOCKET, SO_BROADCAST },
		{ 0xffff, 0x0080, SOL_SOCKET, SO_LINGER }, { 0xffff, 0x0100, SOL_SOCKET, SO_OOBINLINE }, { 0xffff, 0x1001, SOL_SOCKET, SO_SNDBUF },
		{ 0xffff, 0x1002, SOL_SOCKET, SO_RCVBUF }, { 0xffff, 0x1007, SOL_SOCKET, SO_ERROR }, { 6, 1, IPPROTO_TCP, TCP_NODELAY },
		{ 0, 3, IPPROTO_IP, IP_TOS }, { 0, 9, IPPROTO_IP, IP_MULTICAST_IF }, { 0, 10, IPPROTO_IP, IP_MULTICAST_TTL },
		{ 0, 11, IPPROTO_IP, IP_MULTICAST_LOOP }, { 0, 12, IPPROTO_IP, IP_ADD_MEMBERSHIP }, { 0, 13, IPPROTO_IP, IP_DROP_MEMBERSHIP },
	};
	unsigned int i;
	int rc;

	for(i = 0; i < sizeof(options) / sizeof(options[0]); i++) if((options[i][0] & 0xffff) == level && options[i][1] == option) {
		if(set) return NetResult(setsockopt(fd, options[i][2], options[i][3], data, *size));
		rc = getsockopt(fd, options[i][2], options[i][3], data, size);
		if(!rc && option == 0x1007 && level == 0xffff) {
			// (an errno as well)
			errno = *(int *)data;
			*(int *)data = errno ? -NetResult(-1) : 0;
		}
		// (Linux tells twice the size)
		if(!rc && level == 0xffff && (option == 0x1001 || option == 0x1002)) *(int *)data /= 2;
		return NetResult(rc);
	}
	errno = ENOPROTOOPT;
	return NetResult(-1);
}

/* (the sets have the same bits as those of Linux) */
int HostSelect(int count, void *read, void *write, void *except) {
	struct timeval now = { 0, 0 };

	return NetResult(select(count, read, write, except, &now));
}

/* 0: unknown. Only /etc/hosts: a program without shared libraries has no more */
unsigned int HostLookUp(const char *name) {
	unsigned int found = 0;
	struct in_addr address;
	char line[512], *word;
	FILE *f;

	if(inet_aton(name, &address)) return address.s_addr;
	f = fopen("/etc/hosts", "r");
	while(f && !found && fgets(line, sizeof(line), f)) {
		word = strtok(line, " \t\n");
		if(!word || !inet_aton(word, &address)) continue;
		while((word = strtok(NULL, " \t\n"))) if(!strcasecmp(word, name)) found = address.s_addr;
	}
	if(f) fclose(f);
	return found;
}

int HostName(char *to, int size) { return gethostname(to, size); }
