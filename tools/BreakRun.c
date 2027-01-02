/*
 * BreakRun.c - runs a command and stops it with CTRL-C (for ci/gui-test.sh)
 *
 *   BreakRun name readyfile output breaks command...
 *
 * Sends CTRL-C once the command has made the file "readyfile" (or after so
 * many seconds, if that is a number), and prints
 * the return code and how long the command took to end. breaks: how many
 * CTRL-C, one per second; 0: only wait for the end. With a "c" behind it the
 * command reads from a console window. With a "t" the process "Printer", a
 * thread of ci/BreakTest.java, gets the CTRL-C.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define TIMEOUT	(60 * 50)	/* ticks for the end, and three times this for the start */

static char command[512];
static char *output;
static int console, thread;
static volatile int done;
static volatile long result = -1;
static struct Process *runner;

static void Runner(void) {
	BPTR in = Open((STRPTR)(console ? "CON:0/20/400/80/BreakRun" : "NIL:"), MODE_OLDFILE);
	BPTR out = Open((STRPTR)output, MODE_NEWFILE);

	result = SystemTags((STRPTR)command, SYS_Input, in, SYS_Output, out, SYS_UserShell, TRUE,
	                    NP_StackSize, 65536, TAG_END);
	if(in) Close(in);
	if(out) Close(out);
	Forbid();
	done = 1;
}

static long Now(void) {
	struct DateStamp d;
	DateStamp(&d);
	return d.ds_Minute * 3000L + d.ds_Tick;
}

/* Every process below the runner that runs the command "java" or "javac" */
static void Break(void) {
	struct Process *p;
	struct CommandLineInterface *cli;
	char *name;
	int i, n;

	Forbid();
	if(thread) {
		struct Task *task = FindTask((STRPTR)"Printer");
		if(task) Signal(task, SIGBREAKF_CTRL_C);
		Permit();
		return;
	}
	for(i = 1; i < 30; i++) {
		p = FindCliProc(i);
		if(!p || !p->pr_CLI) continue;
		cli = (struct CommandLineInterface *)BADDR(p->pr_CLI);
		name = (char *)BADDR(cli->cli_CommandName);
		if(!name) continue;
		if(name[0] < 32) { n = name[0]; name++; }
		else n = strlen(name);
		if(n >= 5 && name[n - 1] == 'c') n--;
		if(n >= 4 && !strncmp(name + n - 4, "java", 4)) Signal(&p->pr_Task, SIGBREAKF_CTRL_C);
	}
	Permit();
}

int main(int argc, char **argv) {
	int i, breaks, sent;
	long start;
	BPTR lock;

	if(argc < 6) return 20;
	output = argv[3];
	breaks = atoi(argv[4]);
	console = strchr(argv[4], 'c') != NULL;
	thread = strchr(argv[4], 't') != NULL;
	for(i = 5; i < argc; i++) {
		if(i > 5) strcat(command, " ");
		strcat(command, argv[i]);
	}
	DeleteFile((STRPTR)argv[2]);
	runner = CreateNewProcTags(NP_Entry, (ULONG)Runner, NP_StackSize, 16384, NP_Name, (ULONG)"BreakRun runner", TAG_END);
	if(!runner) return 20;

	start = Now();
	if(atoi(argv[2]) > 0)
		for(i = atoi(argv[2]); i > 0 && !done; i--) Delay(50);
	else if(breaks) {
		while(!done && !(lock = Lock((STRPTR)argv[2], ACCESS_READ))) {
			Delay(10);
			if(Now() - start > 3 * TIMEOUT) break;
		}
		if(done || !lock) printf("%s: not ready\n", argv[1]);
		else UnLock(lock);
		Delay(50);
	}
	start = Now();
	for(sent = 0; !done && Now() - start < (breaks ? 1 : 3) * TIMEOUT; ) {
		if(sent < breaks && Now() - start >= sent * 50) {
			Break();
			sent++;
		}
		Delay(2);
	}
	if(!done) {
		printf("%s: DOES NOT END\n", argv[1]);
		fflush(stdout);
		for(;;) Delay(500);		/* the runner uses this program's code */
	}
	printf("%s: rc %ld, %ld.%ld s\n", argv[1], result, (Now() - start) / 50, (Now() - start) % 50 / 5);
	return 0;
}
