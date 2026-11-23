/* <inttypes.h> for A/UX (libaux): int32_t is int, int64_t is long long,
   intptr_t is int, as gcc's <stdint.h> defines them for this target. */
#ifndef __auxext_inttypes_h
#define __auxext_inttypes_h

#include <stdint.h>
#include <stdlib.h>

#define PRId8 "d"
#define PRIi8 "i"
#define PRIo8 "o"
#define PRIu8 "u"
#define PRIx8 "x"
#define PRIX8 "X"
#define PRId16 "d"
#define PRIi16 "i"
#define PRIo16 "o"
#define PRIu16 "u"
#define PRIx16 "x"
#define PRIX16 "X"
#define PRId32 "d"
#define PRIi32 "i"
#define PRIo32 "o"
#define PRIu32 "u"
#define PRIx32 "x"
#define PRIX32 "X"
#define PRId64 "lld"
#define PRIi64 "lli"
#define PRIo64 "llo"
#define PRIu64 "llu"
#define PRIx64 "llx"
#define PRIX64 "llX"
#define PRIdMAX "lld"
#define PRIiMAX "lli"
#define PRIoMAX "llo"
#define PRIuMAX "llu"
#define PRIxMAX "llx"
#define PRIXMAX "llX"
#define PRIdPTR "d"
#define PRIiPTR "i"
#define PRIoPTR "o"
#define PRIuPTR "u"
#define PRIxPTR "x"
#define PRIXPTR "X"

#define SCNd32 "d"
#define SCNi32 "i"
#define SCNu32 "u"
#define SCNx32 "x"
#define SCNd64 "lld"
#define SCNu64 "llu"
#define SCNx64 "llx"

typedef struct
{
    intmax_t quot;
    intmax_t rem;
} imaxdiv_t;

#ifdef __cplusplus
extern "C" {
#endif
intmax_t strtoimax(const char *__nptr, char **__endptr, int __base);
uintmax_t strtoumax(const char *__nptr, char **__endptr, int __base);
intmax_t imaxabs(intmax_t __v);
imaxdiv_t imaxdiv(intmax_t __n, intmax_t __d);
#ifdef __cplusplus
}
#endif

#define strtoimax(n, e, b) ((intmax_t)strtoll((n), (e), (b)))
#define strtoumax(n, e, b) ((uintmax_t)strtoull((n), (e), (b)))
#define imaxabs(v) ((intmax_t)llabs(v))

#endif
