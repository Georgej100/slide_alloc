#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "libslide.h"



void* worker(void* arg)
{
    table_id_t ids[100];
    
    for (int i = 0; i < 100; i++)
    {
        ids[i] = salloc((rand() % (200 - 1 + 1) + 1));
        if(ids[i] < 0)
        {
            printf("Invalid id %d\n", ids[i]);
        }
        printf("%d\n", ids[i]);
        sfree(ids[i]);
    }
    printf("Done\n");

    arg = arg;

    *ids = *ids;

    return NULL;
}

int main(void)
{
    if(heap_init(1000 * 4096, 9000) != 0)
    {
        perror("heap init failed");
        return -1;
    }

    table_id_t idid = salloc(13);
    idid = idid;

    pthread_t thread[100];

    for (int i = 0; i < 100; i++)
    {
        pthread_create(&thread[i], NULL, worker, NULL);
    }

    for (int i = 0; i < 100; i++)
    {
        pthread_join(thread[i], NULL);
    }

    print_heap();
    //print_master_table(&master_table);
    
    
    
    printf("__________________________\n");

    table_id_t id = salloc(13);
    id = id;
    dereference(id);

    bubble_compact();

    
    
    print_heap();
    //print_master_table();

    while(1) {}

    return 0;    
}

