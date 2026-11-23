#ifndef _FNMATCH_H
#define _FNMATCH_H

/* fnmatch() for A/UX, from libaux */

#define FNM_NOMATCH     1
#define FNM_NOESCAPE    0x01
#define FNM_PATHNAME    0x02
#define FNM_PERIOD      0x04

#ifdef __cplusplus
extern "C" {
#endif

int fnmatch(const char *__pattern, const char *__string, int __flags);

#ifdef __cplusplus
}
#endif

#endif
