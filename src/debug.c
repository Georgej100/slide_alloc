#include <stdio.h>
#include "debug.h"
#include "alloc.h"
#include "masks.h"
#include "tagging.h"



void print_heap()
{    
#ifdef DEBUG
    heap_chunk_t* pointer = (void*)global_heap.memory;
    int n = 1; // Manual stop, compile with 1 to override

    while(n != 0)
    {
        if(pointer == atomic_load(&global_heap.state).head) // Unsafe mabye
        {
            
            printf("CHUNK @ %p | Raw pointer @ %p \nID: %d | Size: %d | STATUS: %d \nEND OF HEAP | HEAP->Head @ %p\n" , (void*)pointer, (void*)pointer + sizeof(heap_chunk_t), -1,  (int)atomic_load(&global_heap.state).size, pointer->flags, (void*)atomic_load(&global_heap.state).head );
            break;
        }
        
        printf("CHUNK @ %p | Raw pointer @ %p \nID: %d | Size: %d | STATUS: %d " , (void*)pointer, (void*)pointer + sizeof(heap_chunk_t), pointer->id,  (int)pointer->size,  pointer->flags);
        pointer = (void*)pointer + sizeof(heap_chunk_t) + pointer->size;
        printf("Next Chunk @ %p\n", (void*)pointer);
    }

#endif
}

void print_master_table()
{
#ifdef DEBUG

    for(uint32_t id = 0; id < 9000; id++)
    {
        controls_t controls = atomic_load(&global_table[id].controls);
        printf("ID: %d, STATUS: %s, REFs: %d\n", id, IS_TFLAG(controls.reference_count, FLAG_SHIFT) == 1 ? "INUSE" : "FREE", GET_TNORMAL(controls.reference_count, FLAG_SHIFT));
    }

#endif
}