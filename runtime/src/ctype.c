/* ctype functions missing from A/UX 3.1's libc. */
#include <ctype.h>

int isblank(int c)
{
    return c == ' ' || c == '\t';
}
