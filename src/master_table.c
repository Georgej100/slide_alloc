#include <stddef.h>
#include <stdint.h>
#include <memory.h>
#include "master_table.h"
#include "masks.h"
#include "assert.h"
#include "tagging.h"
#include "../lstack/lstack.h"

#include <stdio.h>

table_entry_t* global_table;
master_table_t global_table_state;

lstack_t freelist;

int master_table_init(void* entries, unsigned int num)
{
    global_table = entries;
    global_table_state.amount_entries = num;
    global_table_state.entries = entries;

    lstack_init(&freelist, num * sizeof(table_id_t));

    for (uint64_t id = 0; id < global_table_state.amount_entries; id++) 
    {
        lstack_push(&freelist, (void*)id);
        memset(&global_table[id].controls, 0, sizeof(controls_t));      

    }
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
