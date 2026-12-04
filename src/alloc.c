#include <stdint.h>
#include <stddef.h>
#include <threads.h>
#include <stdio.h>
#include "alloc.h"
#include "assert.h"
#include "masks.h"
#include "master_table.h"
#include "tagging.h"
#include "heap_manager.h"
#include "../lstack/lstack.h"

heap_t global_heap;

int heap_init(size_t initial_size, size_t num_entries)
{
    ASSERT_RET(initial_size > sizeof(heap_chunk_t) + 1, HEAP_INIT_LOW_MEMORY);
    ASSERT_RET(initial_size <= SIZE_MAX / HEAP_COUNT, HEAP_INIT_INVALID_MEMORY);

    void* table = get_memory(num_entries * sizeof(table_entry_t));
    if (table == NULL)
    {
        return -1;
    }

    master_table_init(table, num_entries);

    // One contiguous region, split into HEAP_COUNT slots.
    void* heap_memory = get_memory(initial_size * HEAP_COUNT);
    if (heap_memory == NULL)
    {
        return -1;
    }

    global_heap.master_table = &global_table_state;
    global_heap.memory = heap_memory;
    global_heap.slot_capacity = initial_size;
    atomic_store(&global_heap.active, 0);

    for (size_t i = 0; i < HEAP_COUNT; i++)
    {
        heap_slot_t* slot = &global_heap.slots[i];
        slot->memory = (char*)heap_memory + i * initial_size;
        slot->capacity = initial_size;

        heap_state_t tmp = {
            .head = (heap_chunk_t*)slot->memory,
            .size = initial_size,
        };
        atomic_store(&slot->state, tmp);
    }

    return HEAP_INIT_SUCCESS;
}

/* Try to bump-allocate `required` bytes from one slot. 1 = success, 0 = full. */
static int slot_reserve(heap_slot_t* slot, size_t required, heap_chunk_t** out)
{
    heap_state_t current = atomic_load(&slot->state);
    heap_state_t next;

    do
    {
        if (current.size < required)
        {
            return 0;
        }
        next.head = (heap_chunk_t*)((char*)current.head + required);
        next.size = current.size - required;
    } while (!atomic_compare_exchange_weak(&slot->state, &current, next));

    *out = current.head;
    return 1;
}

table_id_t salloc(size_t size)
{
    ASSERT_RET(size > 0, HEAP_ALLOC_TOO_SMALL);

    size_t required = sizeof(heap_chunk_t) + size;

    // Can never fit in any slot, so don't burn an id or cycle.
    if (required > global_heap.slot_capacity)
    {
        return HEAP_ALLOC_TOO_SMALL;
    }

    table_id_t id = get_next_id();
    if (id < 0)
    {
        perror("NO IDS");
        return HEAP_ALLOC_NO_IDS;
    }

    size_t start = atomic_load(&global_heap.active);
    heap_chunk_t* chunk = NULL;
    int found = 0;

    for (size_t i = 0; i < HEAP_COUNT; i++)
    {
        size_t idx = (start + i) % HEAP_COUNT;

        if (slot_reserve(&global_heap.slots[idx], required, &chunk))
        {
            if (i != 0)
            {
                atomic_store(&global_heap.active, idx);   // rotate
            }
            found = 1;
            break;
        }
    }

    if (!found)
    {
        return_id(id);
        perror("NO SPACE\n");
        return HEAP_ALLOC_TOO_SMALL;
    }

    global_table[id].raw = ((char*)chunk + sizeof(heap_chunk_t)) - (char*)global_heap.memory;

    SET_TFLAG(global_table[id].reference_count, FLAG_SHIFT);

    setup_chunk(chunk, size, id, CHUNK_USE_MASK);

    return id;
}

void setup_chunk(heap_chunk_t* chunk, size_t size, table_id_t id, uint8_t flags)
{
    ATOMIC_SET_FLAG(&chunk->flags, flags);
    chunk->size = size;
    chunk->id = id;
}

/* sfree, dereference and exit_dereference are unchanged: raw is still an
 * offset from global_heap.memory, which now spans all slots. */

int sfree(table_id_t id)
{
    int8_t entry = atomic_load(&global_table[id].reference_count);
    for (;;) {
        if (!IS_TFLAG(entry, FLAG_SHIFT)) return 0;
        if (GET_TNORMAL(entry, FLAG_SHIFT) > 0) return -1;            // still referenced
        if (GET_TNORMAL(entry, FLAG_SHIFT) == -1) {                   // compactor is moving it
            entry = atomic_load(&global_table[id].reference_count);
            continue;
        }
        int8_t locked = entry;
        locked = -1;
        if (atomic_compare_exchange_weak(&global_table[id].reference_count, &entry, locked)) break;
    }

    heap_chunk_t* chunk = global_heap.memory + global_table[id].raw - sizeof(heap_chunk_t);
    chunk->id = -1;
    CLEAR_FLAG(chunk->flags, CHUNK_USE_MASK);

    atomic_store(&global_table[id].reference_count, 0);

    ASSERT_RET(return_id(id) != MASTER_RETURN_UNUSED, -2);
    return 0;
}

void* dereference(table_id_t id)
{
    
    if (id > global_table_state.amount_entries)
    {
        perror("INVALID ID\n");
    }
    
    int8_t current = atomic_load(&global_table[id].reference_count);
    int8_t new = current;

    do
    {
        if(!IS_TFLAG(current, FLAG_SHIFT))
        {
            return NULL;
        }

        new = current;
        

        while(GET_TNORMAL(atomic_load(&global_table[id].reference_count), FLAG_SHIFT) == -1);
        new += 1;
    } while (!atomic_compare_exchange_weak(&global_table[id].reference_count, &current, new));

    return global_table[id].raw + (void*)global_heap.memory;
    
}

int exit_dereference(table_id_t id)
{
    int8_t current = atomic_load(&global_table[id].reference_count);
    int8_t new = current;

    do
    {
        if(!(GET_TNORMAL(current, FLAG_SHIFT) > 0) || (!IS_TFLAG(current, FLAG_SHIFT)))
        {
            return -1;
        }
        new = current;
        new -= 1;
        SET_TFLAG(new, FLAG_SHIFT);
    } while (!atomic_compare_exchange_weak(&global_table[id].reference_count, &current, new));

    return 0;
    
}