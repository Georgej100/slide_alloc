#pragma once
#include <stdint.h>
#include <stdatomic.h>

#define MASTER_INIT_SUCCESS 0
#define MASTER_INIT_NO_TABLE -1

#define MASTER_GET_NONE_LEFT -1
#define MASTER_GET_SUCCESS 0

#define MASTER_RETURN_UNUSED -1

#define ENTRY_USE_MASK (1 << 0)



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
        _Atomic table_entry_t* next;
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

extern table_entry_t* global_table;
extern master_table_t global_table_state;

int master_table_init(void* entries, unsigned int num);

int get_next_id(table_id_t* id);

int return_id(table_id_t id);
