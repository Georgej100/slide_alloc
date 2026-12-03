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

heap_t global_heap[7];
uint8_t heap_code;

int heap_init(size_t initial_size, size_t num_entries)
{
    ASSERT_RET(initial_size > sizeof(heap_chunk_t) + 1, HEAP_INIT_LOW_MEMORY);

    void* table = get_memory(num_entries * sizeof(table_entry_t));
    if(table == NULL)
    {
        return -1;
    }

    master_table_init(table, num_entries);

    for (uint8_t i = 0; i < 7; i++)
    {
        void* heap_memory = get_memory(initial_size);
        if(heap_memory == NULL)
        {
            return -1;
        }

        global_heap[i].master_table = &global_table_state;
        global_heap[i].memory = heap_memory;  
        
        heap_chunk_t* first = (heap_chunk_t*)heap_memory;
        first->size = (initial_size) - sizeof(heap_chunk_t);
        CLEAR_FLAG(first->flags, CHUNK_USE_MASK);

        heap_state_t tmp = {
            .head = first,
            .size = initial_size,
        };

        atomic_store(&global_heap[i].state, tmp);
    }

    return HEAP_INIT_SUCCESS;
}

table_id_t salloc(size_t size)
{    
    //fprintf(stdout, "%ld\n", atomic_load(&global_heap.state).size);
    ASSERT_RET(size > 0, HEAP_ALLOC_TOO_SMALL);

    heap_state_t current = atomic_load(&global_heap[heap_code].state);
    heap_state_t next;

    size_t required = sizeof(heap_chunk_t) + size;

    table_id_t id = get_next_id();

    if (id < 0)
    {
        perror("NO IDS");
        return HEAP_ALLOC_NO_IDS;
    }

    do
    {
        
        if(current.size < required)
        {
            return_id(id);
            perror("NO SPACE\n");
            return HEAP_ALLOC_TOO_SMALL;
        }
        next = current;

        next.head = (void*)current.head + required;

        next.size = (next.size - required);

    } while (!atomic_compare_exchange_weak(
        &global_heap[heap_code].state,
        &current,
        next
    ));

    //printf("%ld\n", next.size);


    heap_chunk_t* chunk = current.head;

    global_table[id].raw = ((void*)chunk + sizeof(heap_chunk_t)) - global_heap[heap_code].memory;
    
    SET_TFLAG(global_table[id].reference_count, FLAG_SHIFT);

    setup_chunk((void*)chunk, size, id, CHUNK_USE_MASK);


    return id;
}

void setup_chunk(heap_chunk_t* chunk, size_t size, table_id_t id, uint8_t flags)
{
    ATOMIC_SET_FLAG(&chunk->flags, flags);
    chunk->size = size;
    chunk->id = id;
    
}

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

    heap_chunk_t* chunk = global_heap[heap_code].memory + global_table[id].raw - sizeof(heap_chunk_t);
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