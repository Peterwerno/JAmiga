/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * ci/os4run: runs an AmigaOS 4 program under Linux on a PowerPC (or in
 * qemu-ppc), like vamos does it with 68k programs. host.c is the side of
 * Linux, system.c the side of the Amiga; this is what they tell each other. */
#ifndef OS4RUN_EMU_H
#define OS4RUN_EMU_H

struct HostStat {
	int directory;
	unsigned int size;
	unsigned int seconds;	/* since 1970, local time */
	int writable;
};

/* host.c */
void *HostAlloc(unsigned int size, unsigned int align);
void HostFree(void *memory);
void *HostAllocCode(unsigned int size);
void HostExecutable(void *memory, unsigned int size);
unsigned int HostUsed(void);		/* bytes allocated now */
int HostOpen(const char *path, int mode);	/* 0 read, 1 new, 2 read and write, 3 the same and created */
int HostRead(int fd, void *to, int length);
int HostWrite(int fd, const void *from, int length);
int HostSeek(int fd, int offset, int whence);
int HostTruncate(int fd, int size);
void HostClose(int fd);
int HostTty(int fd);
int HostReady(int fd, int microseconds);	/* is there something to read? */
int HostStat(const char *path, struct HostStat *to);
int HostStatFd(int fd, struct HostStat *to);
void *HostOpenDir(const char *path);
const char *HostNextDir(void *dir);
void HostCloseDir(void *dir);
int HostMakeDir(const char *path);
int HostRemove(const char *path);
int HostIsOpen(const char *path);
int HostRename(const char *from, const char *to);
int HostTouch(const char *path, unsigned int seconds);
int HostFormat(char *to, int size, const char *format, void *args);
const char *HostGetenv(const char *name);
void HostSetenv(const char *name, const char *value);
void HostTime(unsigned int *seconds, unsigned int *micro);	/* since 1970, local time */
void HostClock(unsigned int *seconds, unsigned int *micro);	/* since the start */
void HostIdle(unsigned int micro);
void HostExit(int code) __attribute__((noreturn));
void *HostContext(void (*entry)(void), void *stack, unsigned int size);
void HostFreeContext(void *context);
void HostSwitch(void *from, void *to);
unsigned int *HostRegisters(void *context);	/* r0 to r31 */
void HostTicks(void (*tick)(void));
void HostTrace(unsigned int *stackPointer);
/* another os4run with the program, its input and output; then its result */
int HostStart(const char *program, const char *args, const char *dir, int *to, int *from);
void HostBreak(int child);
int HostWait(int child);
extern char *hostRoot;	/* Linux path of the start */

/* system.c */
void SystemInit(void);
void *SystemBase(void);	/* SysBase */
int SystemRun(int (*entry)(char *, int, void *), const char *program, char *args);
void SystemTasks(void);		/* prints what they do */
void Break(void);		/* Ctrl-C in the shell */
void SystemMissing(unsigned int slot, void *caller);


struct HostAddress { unsigned int address; unsigned short port; };
enum { HOST_BIND, HOST_CONNECT, HOST_LISTEN, HOST_ACCEPT, HOST_SEND, HOST_RECEIVE, HOST_SHUTDOWN, HOST_OWN_NAME, HOST_OTHER_NAME, HOST_NO_WAITING, HOST_AVAILABLE };
int HostSocket(int stream);
int HostNet(int what, int fd, void *data, int length, int flags, struct HostAddress *address);
int HostOption(int fd, int level, int option, void *data, unsigned int *size, int set);
int HostSelect(int count, void *read, void *write, void *except);
unsigned int HostLookUp(const char *name);
int HostName(char *to, int size);
#endif
