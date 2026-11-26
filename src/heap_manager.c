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


// https://stackoverflow.com/questions/22970621/aligning-virtual-address-to-immediate-next-page-boundary
int release_memory(void* start, size_t size) 
{
    long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        return -1;
    }

    uintptr_t start_addr = (uintptr_t)start;
    uintptr_t end_addr = start_addr + size;

    uintptr_t page_start = (start_addr + page_size - 1) & ~((uintptr_t)page_size - 1);
    uintptr_t page_end = end_addr & ~((uintptr_t)page_size - 1);
    if (page_end <= page_start) {
        return 0; 
    }

    return madvise((void*)page_start, page_end - page_start, MADV_DONTNEED);
}

#endif

#ifdef USE_EMBEDDED_SYS

void* get_memory(size_t size)
{
    return 0;
}

#endif

