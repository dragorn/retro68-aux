/* <resolv.h>: the libc resolver functions A/UX doesn't declare */
#ifndef __auxext_resolv_h
#define __auxext_resolv_h

#ifdef __cplusplus
extern "C" {
#endif

int res_init(void);
int res_query(const char *__dname, int __class, int __type, unsigned char *__answer,
              int __anslen);
int res_search(const char *__dname, int __class, int __type, unsigned char *__answer,
               int __anslen);
int res_querydomain(const char *__name, const char *__domain, int __class, int __type,
                    unsigned char *__answer, int __anslen);
int res_send(const unsigned char *__msg, int __msglen, unsigned char *__answer,
             int __anslen);
int dn_expand(const unsigned char *__msg, const unsigned char *__eom,
              const unsigned char *__src, char *__dst, int __dstsize);
int dn_comp(const char *__src, unsigned char *__dst, int __dstsize, unsigned char **__dnptrs,
            unsigned char **__lastdnptr);
int dn_skipname(const unsigned char *__src, const unsigned char *__eom);

#ifdef __cplusplus
}
#endif

#endif
