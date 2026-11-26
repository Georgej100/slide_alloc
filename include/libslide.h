#pragma once
#include <stdint.h>

typedef struct 
{
    uint16_t flags;
    int8_t reference_count;
} controls_t;

typedef struct table_entry_t table_entry_t;
struct table_entry_t 
{
    //union 
    //{
        void* raw;
        table_entry_t* next;
    //};

    _Atomic controls_t controls;
};

typedef short table_id_t;

typedef struct 
{
    table_entry_t* entries;
    _Atomic table_entry_t* head;
    uint32_t amount_entries;
} master_table_t;

typedef struct
{
    size_t size;
    table_id_t id; 
    _Atomic uint8_t flags;
} heap_chunk_t;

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

int bubble_compact(heap_t* heap);

void print_heap(heap_t* heap);

void print_master_table(master_table_t* master);