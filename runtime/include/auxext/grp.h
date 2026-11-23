/* <grp.h>: group database and supplementary groups */
#ifndef __auxext_grp_h
#define __auxext_grp_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void setgrent(void);
void endgrent(void);
int initgroups(const char *__user, gid_t __group);
int setgroups(int __n, const gid_t *__groups);

#ifdef __cplusplus
}
#endif

#endif
