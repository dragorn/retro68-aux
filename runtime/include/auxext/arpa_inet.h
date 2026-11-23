/* libaux additions to <arpa/inet.h> */
#ifndef __auxext_arpa_inet_h
#define __auxext_arpa_inet_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

struct in_addr;
int inet_aton(const char *__cp, struct in_addr *__addr);
const char *inet_ntop(int __af, const void *__src, char *__dst, size_t __size);
int inet_pton(int __af, const char *__src, void *__dst);

#ifndef INET_ADDRSTRLEN
#define INET_ADDRSTRLEN 16
#endif

#ifdef __cplusplus
}
#endif

#endif
