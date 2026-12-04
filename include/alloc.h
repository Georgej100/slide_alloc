#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include "master_table.h"

#define INC_BUFFER 100

#define HEAP_COUNT 32

#define HEAP_INIT_SUCCESS 0
#define HEAP_INIT_INVALID_MEMORY -1
#define HEAP_INIT_LOW_MEMORY -2
#define HEAP_INIT_INVALID_HEAP -3

#define HEAP_ALLOC_INVALID_HEAP -1
#define HEAP_ALLOC_TOO_SMALL -2
#define HEAP_ALLOC_NO_IDS -3

#define CHUNK_USE_MASK (1 << 0)

typedef struct
{
    size_t size;
    table_id_t id;
    _Atomic uint8_t flags;
    uint8_t slot;
} heap_chunk_t;

typedef struct
{
    heap_chunk_t* head;   // next free byte (bump pointer)
    size_t size;          // bytes remaining after head
} heap_state_t;

/* One of the HEAP_COUNT independent heaps. */
typedef struct
{
    void* memory;                 // start of this slot
    size_t capacity;              // bytes in this slot
    _Atomic size_t free;
    _Atomic heap_state_t state;
    
} heap_slot_t;

typedef struct
{
    void* memory;                 // base of the whole region (raw offsets are relative to this)
    master_table_t* master_table;
    size_t slot_capacity;
    _Atomic size_t active;        // slot salloc tries first
    heap_slot_t slots[HEAP_COUNT];
} heap_t;

extern heap_t global_heap;

/*
 * Initialises global_heap as HEAP_COUNT heaps of initial_size bytes each.
 *  Size must be greater than sizeof(heap_chunk_t) + 1
 *
 *  Returns 0 on success or error code beginning in HEAP_INIT
 */
int heap_init(size_t initial_size, size_t num_entries);

table_id_t salloc(size_t size);

int sfree(table_id_t id);

void setup_chunk(heap_chunk_t* chunk, size_t size, table_id_t id, uint8_t flags);

void* dereference(table_id_t id);

int exit_dereference(table_id_t id);