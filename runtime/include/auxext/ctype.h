/* <ctype.h>: libaux additions */
#ifndef __auxext_ctype_h
#define __auxext_ctype_h

#ifdef __cplusplus
extern "C" {
#endif

int isblank(int __c);

/* A/UX only defines it outside _POSIX_SOURCE */
#ifndef isascii
#define isascii(c) (!((c) & ~0177))
#endif

#ifdef __cplusplus
}
#endif

#endif
