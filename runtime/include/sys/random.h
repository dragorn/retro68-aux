/* <sys/random.h> for A/UX (libaux): getrandom() without a kernel RNG. */
#ifndef __auxext_sys_random_h
#define __auxext_sys_random_h

#include <sys/types.h>

#define GRND_NONBLOCK 0x01
#define GRND_RANDOM 0x02

#ifdef __cplusplus
extern "C" {
#endif

ssize_t getrandom(void *__buf, size_t __len, unsigned int __flags);
int getentropy(void *__buf, size_t __len);

#ifdef __cplusplus
}
#endif

#endif
