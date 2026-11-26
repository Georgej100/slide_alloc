#pragma once
#include <stdint.h>

typedef short table_id_t;

typedef struct 
{
    table_entry_t* entries;
    _Atomic table_entry_t* head;
    uint32_t amount_entries;
} master_table_t;

typedef struct
{
    heap_chunk_t* head;
    size_t size;
} heap_state_t;

typedef struct
{
    void* memory;
    void* memory_request_callback;
    master_table_t* master_table;
    _Atomic heap_state_t state;
} heap_t;

int heap_init(heap_t* heap, size_t initial_size, master_table_t* master_table, size_t num_entries);

table_id_t salloc(heap_t* heap, size_t size);

int sfree(heap_t* heap, table_id_t id);

void* dereference(heap_t* heap, table_id_t id);

int exit_dereference(heap_t* heap, table_id_t id);