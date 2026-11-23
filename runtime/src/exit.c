/*
 * atexit() and an exit() that runs the handlers.  A/UX's own exit() only
 * flushes stdio (_cleanup) and calls _exit; this one is linked first and
 * also runs the static destructors in .fini (__aux_fini, from aux.ld).
 */
#include <stdlib.h>
#include <unistd.h>

#define AUX_ATEXIT_MAX 64

extern void _cleanup(void);
extern void __aux_fini(void);
extern void _exit(int) __attribute__((noreturn));

struct handler
{
    void (*fn)(void *);
    void *arg;
    int with_arg;
};

static struct handler handlers[AUX_ATEXIT_MAX];
static int nhandlers;

int __cxa_atexit(void (*fn)(void *), void *arg, void *dso)
{
    (void)dso;
    if (nhandlers >= AUX_ATEXIT_MAX)
        return -1;
    handlers[nhandlers].fn = fn;
    handlers[nhandlers].arg = arg;
    handlers[nhandlers].with_arg = 1;
    nhandlers++;
    return 0;
}

int atexit(void (*fn)(void))
{
    if (nhandlers >= AUX_ATEXIT_MAX)
        return -1;
    handlers[nhandlers].fn = (void (*)(void *))fn;
    handlers[nhandlers].arg = 0;
    handlers[nhandlers].with_arg = 0;
    nhandlers++;
    return 0;
}

void exit(int status)
{
    /* handlers may register more handlers */
    while (nhandlers > 0)
    {
        struct handler h = handlers[--nhandlers];
        if (h.with_arg)
            h.fn(h.arg);
        else
            ((void (*)(void))h.fn)();
    }
    __aux_fini();
    _cleanup();
    _exit(status);
}
