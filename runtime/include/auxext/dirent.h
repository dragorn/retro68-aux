/* <dirent.h>: the BSD directory scanning functions in A/UX's libc
   (they use struct direct, which has the same layout as struct dirent) */
#ifndef __auxext_dirent_h
#define __auxext_dirent_h

#ifdef __cplusplus
extern "C" {
#endif

struct dirent;
int scandir(const char *__dir, struct dirent ***__list, int (*__select)(const struct dirent *),
            int (*__compar)(const struct dirent **, const struct dirent **));
int alphasort(const struct dirent **__a, const struct dirent **__b);

#ifdef __cplusplus
}
#endif

#endif
