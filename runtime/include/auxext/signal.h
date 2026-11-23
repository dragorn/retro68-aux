/* <signal.h>: the BSD signal calls */
#ifndef __auxext_signal_h
#define __auxext_signal_h

#ifdef __cplusplus
extern "C" {
#endif

int killpg(int __pgrp, int __sig);
int sigblock(int __mask);
int sigsetmask(int __mask);
int sigpause(int __mask);

#ifdef __cplusplus
}
#endif

#endif
