#define _GNU_SOURCE
#include <bootlog.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>
#ifdef __linux__
#include <ucontext.h>
#endif

static FILE *g_log;
static char g_mark[160];

static void bootlog_open(void)
{
	const char *home = getenv("HOME");
	char dir[512];
	char path[512];

	/* Visible folder — handheld explorers hide names that start with '.' */
	if (home && home[0])
		snprintf(dir, sizeof(dir), "%s/7kaa", home);
	else
		snprintf(dir, sizeof(dir), "/tmp/7kaa");
	mkdir(dir, 0755);
	snprintf(path, sizeof(path), "%s/boot.log", dir);

	g_log = fopen(path, "a");
	if (!g_log)
		g_log = fopen("/tmp/7kaa-boot.log", "a");
	if (g_log)
		setvbuf(g_log, NULL, _IONBF, 0);
}

void bootlog(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	fflush(stderr);
	va_end(ap);

	if (g_log)
	{
		va_start(ap, fmt);
		vfprintf(g_log, fmt, ap);
		fputc('\n', g_log);
		fflush(g_log);
		va_end(ap);
	}
}

void bootlog_mark(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(g_mark, sizeof(g_mark), fmt, ap);
	va_end(ap);
}

static void on_crash(int sig, siginfo_t *si, void *ucp)
{
	unsigned long pc = 0;
#ifdef __linux__
	if (ucp)
	{
		ucontext_t *uc = (ucontext_t *)ucp;
#if defined(__mips__)
		pc = (unsigned long)uc->uc_mcontext.pc;
#endif
	}
#endif
	bootlog("FATAL signal %d addr=%p pc=0x%lx code=%d mark=%s",
		sig,
		si ? si->si_addr : NULL,
		pc,
		si ? si->si_code : 0,
		g_mark[0] ? g_mark : "-");
	fprintf(stderr, "FATAL signal %d addr=%p pc=0x%lx code=%d mark=%s\n",
		sig,
		si ? si->si_addr : NULL,
		pc,
		si ? si->si_code : 0,
		g_mark[0] ? g_mark : "-");
	fflush(stderr);
	if (g_log)
		fflush(g_log);
	_exit(128 + sig);
}

static void install_crash_handler(int sig)
{
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = on_crash;
	sa.sa_flags = SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	sigaction(sig, &sa, NULL);
}

__attribute__((constructor(101)))
static void bootlog_ctor(void)
{
	char cwd[512];
	bootlog_open();
	bootlog("==== 7kaa boot ====");
	bootlog("build=sigbus-fix1");
	bootlog("pid=%d", (int)getpid());
	bootlog("HOME=%s", getenv("HOME") ? getenv("HOME") : "(null)");
	bootlog("SKCONFIG=%s", getenv("SKCONFIG") ? getenv("SKCONFIG") : "(null)");
	bootlog("SKDATA=%s", getenv("SKDATA") ? getenv("SKDATA") : "(null)");
	bootlog("SDL_VIDEODRIVER=%s", getenv("SDL_VIDEODRIVER") ? getenv("SDL_VIDEODRIVER") : "(null)");
	if (getcwd(cwd, sizeof(cwd)))
		bootlog("cwd=%s", cwd);
	install_crash_handler(SIGSEGV);
	install_crash_handler(SIGBUS);
	install_crash_handler(SIGABRT);
	install_crash_handler(SIGILL);
	install_crash_handler(SIGFPE);
	bootlog("ctors finished, entering runtime");
}
