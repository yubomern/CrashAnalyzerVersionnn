/*
 * test.cpp - intentionally crashes to produce a .core file for
 * crash_analyzer to consume.
 *
 * Usage:
 *   ./crash_test            -> NULL pointer dereference (SIGSEGV)
 *   ./crash_test null       -> NULL pointer dereference (SIGSEGV)
 *   ./crash_test divzero    -> integer division by zero (SIGFPE)
 *   ./crash_test abort      -> failed assertion (SIGABRT)
 *   ./crash_test recurse    -> stack overflow via infinite recursion (SIGSEGV)
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void crash_null_deref(int x) {
    int *p = NULL;
    // 💥 CRASH: writing through a NULL pointer
    *p = x + 1;
}

static int crash_div_zero(int a, int b) {
    // 💥 CRASH: division by zero
    return a / b;
}

static void crash_assert_fail(int value) {
    // 💥 CRASH: assertion failure
    assert(value != 0 && "value must be non-zero");
}

static long crash_recurse(long depth, long acc) {
    // 💥 CRASH: unbounded recursion overflows the stack
    return crash_recurse(depth + 1, acc + depth);
}

int main(int argc, char **argv) {
    const char *mode = (argc > 1) ? argv[1] : "null";

    printf("crash_test: running mode '%s' (pid=%d)\n", mode, getpid());

    if (strcmp(mode, "null") == 0) {
        crash_null_deref(argc);
    } else if (strcmp(mode, "divzero") == 0) {
        int zero = argc - argc; /* always 0, avoids compile-time warning */
        printf("result=%d\n", crash_div_zero(42, zero));
    } else if (strcmp(mode, "abort") == 0) {
        crash_assert_fail(0);
    } else if (strcmp(mode, "recurse") == 0) {
        printf("sum=%ld\n", crash_recurse(0, 0));
    } else {
        fprintf(stderr, "Unknown mode '%s'\n", mode);
        return 2;
    }

    printf("crash_test: should never reach here\n");
    return 0;
}
