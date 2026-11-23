/*
 * Checks gcc's code against A/UX's libc: pointer, double and small struct
 * return values, varargs, callbacks from libc (qsort), and the libaux
 * functions.  Prints PASS/FAIL per check and exits with the failure count.
 */
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <inttypes.h>
#include <unistd.h>

static int failures;

static void check(const char *what, int ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        failures++;
}

static int cmp(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static jmp_buf jb;
static void on_alarm(int sig)
{
    (void)sig;
    longjmp(jb, 1);
}

static int atexit_ran;
static void bye(void)
{
    /* runs after main returns; output proves exit() ran the handler */
    printf("PASS atexit handler ran (%d failures)\n", failures);
    atexit_ran = 1;
}

struct big { int v[5]; };
static struct big make_big(int x)
{
    struct big b = { { x, x + 1, x + 2, x + 3, x + 4 } };
    return b;
}

int main(void)
{
    char buf[64];

    char *p = malloc(32);
    check("malloc returns pointer", p != NULL);
    strcpy(p, "hello");
    check("strcpy/strlen", strlen(p) == 5);
    char *e = getenv("PATH");
    check("getenv returns pointer", e != NULL && strlen(e) > 0);
    free(p);

    check("atof returns double in fp0", atof("2.5") == 2.5);
    check("strtod", strtod("-1.25e2", NULL) == -125.0);
    check("sqrt from libm", fabs(sqrt(2.0) - 1.41421356237) < 1e-9);
    check("sin from libm", fabs(sin(0.5) - 0.479425538604203) < 1e-12);

    sprintf(buf, "%d %s %5.2f", 42, "x", 3.14159);
    check("A/UX sprintf with double vararg", strcmp(buf, "42 x  3.14") == 0);

    snprintf(buf, sizeof buf, "%lld|%llx|%zu|%08.3f|%-4s|", -1234567890123LL,
             0x123456789abcULL, sizeof(long), -3.5, "ab");
    check("libaux snprintf", strcmp(buf, "-1234567890123|123456789abc|4|-003.500|ab  |") == 0);
    check("snprintf truncation", snprintf(buf, 4, "abcdef") == 6 && strcmp(buf, "abc") == 0);
    snprintf(buf, sizeof buf, "%" PRIu64 " %" PRId32, (uint64_t)1 << 40, (int32_t)-7);
    check("inttypes", strcmp(buf, "1099511627776 -7") == 0);

    int v[] = { 5, 3, 9, 1, 7 };
    qsort(v, 5, sizeof v[0], cmp);
    check("qsort calls back into gcc code", v[0] == 1 && v[4] == 9);

    struct in_addr a = inet_makeaddr(10, 1);
    check("inet_makeaddr small struct return", ntohl(a.s_addr) == 0x0a000001);
    check("inet_aton", inet_aton("192.168.1.2", &a) && ntohl(a.s_addr) == 0xc0a80102);
    check("inet_ntoa", strcmp(inet_ntoa(a), "192.168.1.2") == 0);

    struct big b = make_big(3);
    check("large struct return (gcc to gcc)", b.v[0] == 3 && b.v[4] == 7);

    char mm[] = "abcdef";
    memmove(mm + 1, mm, 4);
    check("memmove overlap", strcmp(mm, "aabcdf") == 0);
    check("strtoul", strtoul("0xfffffffe", NULL, 0) == 0xfffffffeUL);
    check("strerror", strlen(strerror(2)) > 0);
    char *d = strdup("dup");
    check("strdup", d && strcmp(d, "dup") == 0);
    free(d);

    long long x = 1234567890123LL;
    check("64-bit arithmetic (libgcc)", x / 1000 == 1234567890LL && x % 1000 == 123);

    signal(SIGALRM, on_alarm);
    if (setjmp(jb) == 0)
    {
        alarm(1);
        for (;;)
            pause();
    }
    check("signal + setjmp/longjmp", 1);

    atexit(bye);
    printf("pid %d\n", (int)getpid());
    return failures;
}
