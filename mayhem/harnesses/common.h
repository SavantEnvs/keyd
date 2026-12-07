/* Shared helpers for the keyd fuzz harnesses (mayhem/ layer, not upstream code). */
#ifndef KEYD_FUZZ_COMMON_H
#define KEYD_FUZZ_COMMON_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

/*
 * Environment mocks (libc, not keyd code):
 *  - fork(): keyboard.c's command() action forks and execs /bin/sh -c <cmd>.
 *    Returning a non-zero pid takes the parent path (wait() then fails with
 *    ECHILD), so the fuzzer never runs a shell command.
 *  - usleep(): macro/IPC timeouts only delay output; skip the sleep.
 */
pid_t fork(void) { return 1; }
int usleep(useconds_t usec) { (void)usec; return 0; }

/* A private scratch directory under $TMPDIR (fallback /tmp), created once. */
static char fuzz_dir[4096];

static const char *fuzz_scratch_dir(void)
{
	if (!fuzz_dir[0]) {
		const char *t = getenv("TMPDIR");
		snprintf(fuzz_dir, sizeof fuzz_dir, "%s/keyd-fuzz-XXXXXX", (t && *t) ? t : "/tmp");
		if (!mkdtemp(fuzz_dir)) {
			perror("mkdtemp");
			abort();
		}
	}
	return fuzz_dir;
}

/* Write buf to <scratch>/<name> and return the path (static storage). */
static const char *fuzz_write_file(const char *name, const void *buf, size_t sz)
{
	static char path[4200];
	FILE *fh;

	snprintf(path, sizeof path, "%s/%s", fuzz_scratch_dir(), name);
	fh = fopen(path, "wb");
	if (!fh) {
		perror("fopen");
		abort();
	}
	if (sz && fwrite(buf, 1, sz, fh) != sz)
		abort();
	fclose(fh);
	return path;
}
#endif
