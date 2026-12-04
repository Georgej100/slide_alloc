#pragma once
#include <stdint.h>
#include <stdatomic.h>

#define MASTER_INIT_SUCCESS 0
#define MASTER_INIT_NO_TABLE -1

#define MASTER_GET_NONE_LEFT -1
#define MASTER_GET_SUCCESS 0

#define MASTER_RETURN_UNUSED -1

#define ENTRY_USE_MASK (1 << 0)


typedef int32_t table_id_t;

typedef struct 
{
    int64_t amount_entries;
    uint32_t* raws;
    _Atomic int8_t* refs;
} master_table_t;

extern master_table_t global_table_state;
extern uint32_t* global_table_raws;
extern _Atomic int8_t* global_table_refs;

int master_table_init(uint32_t* raws, _Atomic int8_t* refs, size_t num);

table_id_t get_next_id();

int return_id(table_id_t id);
