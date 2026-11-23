/*
 * A/UX's malloc is the V7 one: free(NULL) steps back from address 0 and
 * points the allocator's search at garbage, and realloc(NULL, n) frees NULL
 * first.  gcc links with --wrap=free --wrap=realloc so calls come here.
 */
#include <stddef.h>
#include <stdlib.h>

void __real_free(void *ptr);
void *__real_realloc(void *ptr, size_t size);

void __wrap_free(void *ptr)
{
    if (ptr)
        __real_free(ptr);
}

void *__wrap_realloc(void *ptr, size_t size)
{
    if (!ptr)
        return malloc(size);
    return __real_realloc(ptr, size);
}
