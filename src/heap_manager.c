#include <stdint.h>
#include "alloc.h"

#ifdef USE_STD_SYS

#include <unistd.h>
#include <sys/mman.h>

void* get_memory(size_t size)
{
    void* ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED)
    {
        return NULL;
    }
    return ptr;
} 

#endif

#ifdef USE_EMBEDDED_SYS

void* get_memory(size_t size)
{
    return 0;
}

#endif

