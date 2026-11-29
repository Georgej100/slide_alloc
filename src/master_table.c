#include <stddef.h>
#include <stdint.h>
#include <memory.h>
#include "master_table.h"
#include "masks.h"
#include "assert.h"
#include "tagging.h"

#include <stdio.h>

table_entry_t* global_table;
master_table_t global_table_state;

int master_table_init(void* entries, unsigned int num)
{
    global_table = entries;
    global_table_state.amount_entries = num;
    global_table_state.entries = entries;

    for (uint32_t id = 0; id < global_table_state.amount_entries; id++) 
    {
        if (id == global_table_state.amount_entries - 1)
        {
            global_table[id].next = NULL;
            memset(&global_table[id].controls, 0, sizeof(controls_t));         
            atomic_store(&global_table_state.head, (_Atomic table_entry_t*)&global_table[0]);
            return MASTER_INIT_SUCCESS;
        }
        
        memset(&global_table[id].controls, 0, sizeof(controls_t));      
        atomic_store(&global_table[id].next, (_Atomic table_entry_t*)&global_table[id + 1]);

    }
    
    atomic_store(&global_table_state.head, (_Atomic table_entry_t*)&global_table[0]);
    return MASTER_INIT_SUCCESS;
}

#define ENTRY_ID_FROM_ADDR(base, addr) (addr - base)   // Derives the ID using pointer arithmetic

int get_next_id(table_id_t* id) {
    void* old_head = atomic_load(&global_table_state.head);
    table_entry_t* new_node;

    do {
        new_node = UNTAG_PTR(old_head);
        if (new_node == NULL) {
            return -1; // List is empty
        }

        void* next_node = new_node->next; 
        void* new_head = PACK_FLAGS(next_node, EXTRACT_FLAGS(old_head) + 1);

        if (atomic_compare_exchange_weak(&global_table_state.head, &old_head, new_head)) {
            break; 
        }
        
    } while (1);

    
    *id = ENTRY_ID_FROM_ADDR(global_table, new_node);

    controls_t controls = {
        .flags = ENTRY_USE_MASK,
        .reference_count = 0,
    };

    atomic_store(&new_node->controls, controls);

    return MASTER_GET_SUCCESS;
}

int return_id(table_id_t id)
{
    table_entry_t* entry = &global_table[id];

    /*
    if (!IS_FLAG(entry->controls.flags, ENTRY_USE_MASK)) {
        return MASTER_RETURN_UNUSED;
    }
    */
    controls_t controls = {
        .flags = 0,
        .reference_count = 0,
    };

    atomic_store(&entry->controls, controls);

    void* old_head = atomic_load(&global_table_state.head);
    void* new_head;

    do {
        entry->next = UNTAG_PTR(old_head);

        new_head = PACK_FLAGS(entry, EXTRACT_FLAGS(old_head) + 1);

    } while (!atomic_compare_exchange_weak(&global_table_state.head, &old_head, new_head));

    return 0;
}
