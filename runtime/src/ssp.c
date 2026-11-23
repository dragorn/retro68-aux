/*
 * Stack protector support (-fstack-protector*), in place of gcc's libssp.
 * This file must be built without the stack protector: the guard changes
 * while the constructor runs.
 */
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

uintptr_t __stack_chk_guard = 0xff0a0d00;

__attribute__((constructor)) static void ssp_init(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    uintptr_t g = (uintptr_t)tv.tv_sec * 2654435761u ^ (uintptr_t)tv.tv_usec * 40503u ^
                  (uintptr_t)getpid() << 16 ^ (uintptr_t)&tv;
    /* a zero byte stops string overflows from copying the guard */
    __stack_chk_guard = g & ~(uintptr_t)0xff;
}

__attribute__((noreturn)) void __stack_chk_fail(void)
{
    static const char msg[] = "*** stack smashing detected ***: terminated\n";
    write(2, msg, sizeof msg - 1);
    _exit(127);
    __builtin_unreachable();
}
