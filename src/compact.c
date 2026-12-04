#include <memory.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "alloc.h"
#include "masks.h"
#include "master_table.h"
#include "heap_manager.h"
#include "tagging.h"
#include <sys/mman.h>
#include <unistd.h>
#include <stdint.h>

#ifndef MADV_FREE
#define MADV_FREE 8          // older headers; kernel needs >= 4.5
#endif

#define RELEASE_MIN (64 * 1024)   // don't bother with tiny tails

static void slot_release_tail(heap_slot_t* slot)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);

    heap_state_t s = atomic_load(&slot->state);
    char* tail_start = (char*)s.head;
    char* tail_end   = tail_start + s.size;      // == end of slot

    // Round inward so we only touch pages wholly inside the free tail.
    uintptr_t start = ((uintptr_t)tail_start + page - 1) & ~(uintptr_t)(page - 1);
    uintptr_t stop  = (uintptr_t)tail_end & ~(uintptr_t)(page - 1);

    if (stop <= start || stop - start < RELEASE_MIN)
        return;

    // Claim the whole tail so salloc can't write into it mid-madvise.
    heap_state_t claimed = { .head = (heap_chunk_t*)tail_end, .size = 0 };
    if (!atomic_compare_exchange_strong(&slot->state, &s, claimed))
        return;                                  // someone allocated; try next time

    madvise((void*)start, stop - start, MADV_DONTNEED);

    atomic_store(&slot->state, s);               // reopen the tail
}
enum State
{
    FREE,
    UNOBSERVED,
    OBSERVED,
};

/* Compacts a single slot. Returns bytes reclaimed. */
int bubble_compact_slot(size_t slot_idx)
{
    heap_slot_t* slot = &global_heap.slots[slot_idx];

    size_t free_behind = 0;
    heap_chunk_t* cur = slot->memory;
    void* end = atomic_load(&slot->state).head;      // snapshot once

    while ((void*)cur < end)
    {
        size_t span = sizeof(heap_chunk_t) + cur->size;
        heap_chunk_t* next = (void*)cur + span;
        enum State st = FREE;
        table_entry_t* entry = NULL;
        int8_t exp;

        if (cur->id != -1)
        {
            entry = &global_table[cur->id];
            exp = atomic_load(&entry->reference_count);
            for (;;)
            {
                if (!IS_TFLAG(exp, FLAG_SHIFT)) { st = FREE; break; }
                if (GET_TNORMAL(exp, FLAG_SHIFT) != 0) { st = OBSERVED; break; }

                int8_t lock = exp;
                lock = -1;
                SET_TFLAG(lock, FLAG_SHIFT);

                if (atomic_compare_exchange_weak(&entry->reference_count, &exp, lock))
                {
                    void* rw = entry->raw + global_heap.memory;
                    if (rw != (void*)cur + sizeof(heap_chunk_t))
                    {
                        atomic_store(&entry->reference_count, exp);   // not ours: restore, treat as free
                        st = FREE;
                    }
                    else st = UNOBSERVED;
                    break;
                }
            }
        }

        switch (st)
        {
        case FREE:
            free_behind += span;
            break;

        case OBSERVED:
            if (free_behind != 0)
            {
                heap_chunk_t* gap = (void*)cur - free_behind;
                gap->size = free_behind - sizeof(heap_chunk_t);
                gap->id = -1;
                gap->flags = 0;
            }
            free_behind = 0;
            break;

        case UNOBSERVED:
        {
            if (free_behind != 0)
            {
                heap_chunk_t* spot = (void*)cur - free_behind;
                memmove(spot, cur, span);
                entry->raw = ((void*)spot + sizeof(heap_chunk_t)) - global_heap.memory;
            }
            atomic_store(&entry->reference_count, 0 | FLAG_SHIFT);
            break;
        }
        }
        cur = next;
    }

    if (free_behind == 0) return 0;

    heap_chunk_t* gap = (void*)cur - free_behind;
    heap_state_t s = atomic_load(&slot->state);
    while (s.head == cur)
    {
        heap_state_t n = { .head = gap, .size = s.size + free_behind };
        if (atomic_compare_exchange_strong(&slot->state, &s, n))
            return free_behind;
    }
    gap->size = free_behind - sizeof(heap_chunk_t);
    gap->id = -1;
    gap->flags = 0;

    return free_behind;
}

/* Compacts every slot. Returns total bytes reclaimed. */
int bubble_compact(void)
{
    int total = 0;
    for (size_t i = 0; i < HEAP_COUNT; i++)
    {
        total += bubble_compact_slot(i);
        slot_release_tail(&global_heap.slots[i]);
    }
    return total;
}