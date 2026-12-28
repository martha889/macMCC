/* Loaded into the converted game for debugging: prints the stack when it aborts. */
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
static void h(int s) { void *b[64]; int n = backtrace(b, 64); write(2, "\n== abort stack\n", 16); backtrace_symbols_fd(b, n, 2); signal(s, SIG_DFL); raise(s); }
__attribute__((constructor)) static void init(void) { signal(SIGABRT, h); }
