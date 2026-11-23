/* <netdb.h>: prototypes for the K&R-declared resolver functions
   (the K&R declarations themselves are hidden from C++) */
#ifndef __auxext_netdb_h
#define __auxext_netdb_h

#ifdef __cplusplus
extern "C" {
#endif

struct hostent *gethostbyname(const char *__name);
struct hostent *gethostbyaddr(const void *__addr, int __len, int __type);
struct hostent *gethostent(void);
void sethostent(int __stayopen);
void endhostent(void);
struct servent *getservbyname(const char *__name, const char *__proto);
struct servent *getservbyport(int __port, const char *__proto);
struct servent *getservent(void);
struct protoent *getprotobyname(const char *__name);
struct protoent *getprotobynumber(int __proto);
struct protoent *getprotoent(void);
struct netent *getnetbyname(const char *__name);
struct netent *getnetbyaddr(long __net, int __type);
struct netent *getnetent(void);
struct rpcent *getrpcbyname(const char *__name);
struct rpcent *getrpcbynumber(int __number);
struct rpcent *getrpcent(void);
void herror(const char *__s);

#ifdef __cplusplus
}
#endif

#endif
