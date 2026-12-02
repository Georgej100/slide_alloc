#include <memory.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "alloc.h"
#include "masks.h"
#include "master_table.h"
#include "heap_manager.h"

enum State
{
    FREE,
    UNOBSERVED,
    OBSERVED,
};

int bubble_compact(void)
{
    size_t free_behind = 0;
    heap_chunk_t* cur = global_heap.memory;
    void* end = atomic_load(&global_heap.state).head;      // snapshot once

    while ((void*)cur < end)
    {
        size_t span = sizeof(heap_chunk_t) + cur->size;
        heap_chunk_t* next = (void*)cur + span;
        enum State st = FREE;
        table_entry_t* entry = NULL;
        controls_t exp;

        if (cur->id != -1)
        {
            entry = &global_table[cur->id];
            exp = atomic_load(&entry->controls);
            for (;;)
            {
                if (!IS_FLAG(exp.flags, ENTRY_USE_MASK)) { st = FREE; break; }
                if (exp.reference_count != 0)            { st = OBSERVED; break; }

                controls_t lock = exp;                    // rebuilt every try
                lock.reference_count = -1;
                if (atomic_compare_exchange_weak(&entry->controls, &exp, lock))
                {
                    if (entry->raw != (void*)cur + sizeof(heap_chunk_t))
                    {
                        atomic_store(&entry->controls, exp);   // not ours: restore, treat as free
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
                entry->raw = (void*)spot + sizeof(heap_chunk_t);
            }
            controls_t unlocked = { .flags = ENTRY_USE_MASK, .reference_count = 0 };
            atomic_store(&entry->controls, unlocked);
            break;
        }
        }
        cur = next;
    }

    if (free_behind == 0) return 0;                       // fixes #

    heap_chunk_t* gap = (void*)cur - free_behind;
    heap_state_t s = atomic_load(&global_heap.state);
    while (s.head == (void*)cur)
    {
        heap_state_t n = { .head = gap, .size = s.size + free_behind };
        if (atomic_compare_exchange_strong(&global_heap.state, &s, n))
            return free_behind;
    }
    gap->size = free_behind - sizeof(heap_chunk_t);
    gap->id = -1;
    gap->flags = 0;
    return free_behind;
   
    return free_behind;
}