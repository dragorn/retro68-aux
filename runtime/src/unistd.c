/* unistd.h additions for A/UX */
#include <unistd.h>

int getpagesize(void)
{
    return 4096;
}
