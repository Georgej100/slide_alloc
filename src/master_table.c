#include <stddef.h>
#include <stdint.h>
#include <memory.h>
#include "master_table.h"
#include "masks.h"
#include "assert.h"
#include "tagging.h"
#include "../lstack/lstack.h"

#include <stdio.h>

uint32_t* global_table_raws;
_Atomic int8_t* global_table_refs;
master_table_t global_table_state;

lstack_t freelist;

int master_table_init(uint32_t* raws, _Atomic int8_t* refs, size_t num)
{
    global_table_state.amount_entries = num;

    global_table_raws = raws;
    global_table_refs = refs;
    global_table_state.raws = raws;
    global_table_state.refs = refs;

    lstack_init(&freelist, num);

    for (size_t id = 0; id < num; id++) 
    {
        lstack_push(&freelist, (void*)id);     

    }

    //memset(entries, 0, num * sizeof(table_entry_t));
    return MASTER_INIT_SUCCESS;
}

#define ENTRY_ID_FROM_ADDR(base, addr) (addr - base)   // Derives the ID using pointer arithmetic

table_id_t get_next_id() 
{
    table_id_t id = (table_id_t)(intptr_t)lstack_pop(&freelist);
    return id;
}

int return_id(table_id_t id)
{
    lstack_push(&freelist, (void *)(intptr_t)id);

    return 0;
}
