#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "libslide.h"

heap_t heap;
master_table_t master_table;

void* worker(void* arg)
{
    table_id_t ids[100];
    
    for (int i = 0; i < 100; i++)
    {
        ids[i] = salloc(&heap, (rand() % (200 - 1 + 1) + 1));
        if(ids[i] < 0)
        {
            printf("A\n");
        }
        //printf("%d\n", ids[i]);
        sfree(&heap, ids[i]);
    }
    printf("Done\n");

    arg = arg;

    *ids = *ids;

    return NULL;
}

int main(void)
{
    if(heap_init(&heap, 1000 * 4096, &master_table, 90000) != 0)
    {
        perror("heap init failed");
        return -1;
    }

    pthread_t thread[100];

    for (int i = 0; i < 100; i++)
    {
        pthread_create(&thread[i], NULL, worker, NULL);
    }

    for (int i = 0; i < 100; i++)
    {
        pthread_join(thread[i], NULL);
    }

    print_heap(&heap);
    //print_master_table(&master_table);
    
    
    
    printf("__________________________\n");

    table_id_t id = salloc(&heap, 13);
    id = id;

    bubble_compact(&heap);

    
    
    print_heap(&heap);

    while(1) {}

    return 0;    
}

