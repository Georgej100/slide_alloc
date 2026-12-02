#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdatomic.h>
#include <sys/resource.h>
#include <string.h>
#include <unistd.h>
#include "../bench/test_params.h"
#include "../bench/stress_common.h"
#include "libslide.h"


_Atomic size_t total_needed = 0;
_Atomic int align = 0;

static uint64_t rng_state = RNG_SEED;
static inline uint64_t next_u64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void* stress_func(void* arg)
{
    arg = arg;
    Pareto_80_20_6_Data pareto_data;
    Pareto_80_20_6_Init(&pareto_data, (NUM_SLOTS / NUM_THREADS));

    table_id_t slots[(NUM_SLOTS / NUM_THREADS)];
    size_t sizes[(NUM_SLOTS / NUM_THREADS)];
    for (size_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++) 
    {
        if (i % 3 == 0)
        {
            size_t size = rand_inv_size(MAX_ALLOC_SIZE) + MIN_ALLOC_SIZE;
            table_id_t token = salloc(size);
            if(token < 0)
            {
                perror("ALLOCATOR CRASH!!\n");
            }
            slots[i] = token;
            sizes[i] = size;
            atomic_fetch_add(&total_needed, size);
            *(size_t*)dereference(token) = size;
            exit_dereference(token);
        }
        else
        {
            slots[i] = -1;
        }
        
        
        
    }
    atomic_fetch_add(&align, 1);

    int iw = 0;
    while (1)
    {
        uint64_t r64 = next_u64();
        size_t slot = Pareto_80_20_6_Rand(&pareto_data, (uint32_t)(r64 & 0xFFFFFFFF), (uint32_t)(r64 >> 32));

        if(iw % 13 == 0)
        {
            bubble_compact();
        }
        iw++;

        if(slots[slot] == -1)
        {
            size_t size = rand_inv_size(MAX_ALLOC_SIZE) + MIN_ALLOC_SIZE;
            table_id_t token = salloc(size);
            if(token < 0)
            {
                
                perror("ALLOCATOR CRASH!!\n");
                printf("%d\n", token);
                abort();
            }
            slots[slot] = token;
            sizes[slot] = size;
            atomic_fetch_add(&total_needed, size);
            *(size_t*)dereference(token) = size;
            exit_dereference(token);
        }
        else
        {
            if(*(size_t*)dereference(slots[slot]) != sizes[slot])
            {
                perror("HEAP CORRUPTION!!\n");
                printf("%ld\n", *(size_t*)dereference(slots[slot]));
                abort();
            }
            exit_dereference(slots[slot]);
            
            sfree(slots[slot]);
            slots[slot] = -1;
            atomic_fetch_sub(&total_needed, sizes[slot]);
        }
        
    }
    

    return NULL;
}

void* compact(void* arg)
{
    arg = arg;
    while (1)
    {
        printf("%d\n", bubble_compact());
    }
    
}

int main(int argc, char const *argv[])
{
    heap_init(50000 * 4096, (NUM_SLOTS + 100));
    
    srand(RNG_SEED);
    (void)argc;
    FILE* file = fopen(argv[1], "a");
    if (file == NULL) 
    {
        perror("Failed to open output file");
        return 1;
    }    

    pthread_t thread[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_create(&thread[i], NULL, stress_func, NULL);
    }

    //pthread_t compactor;
    //pthread_create(&compactor, NULL, compact, NULL);

    while (align != NUM_THREADS)
    {
        continue;
    }
    

    while(1)
    {
        sleep(1);
        fprintf(file, "%ld, %ld\n", total_needed / 1024, get_current_rss());
        fflush(file);
    }

    exit(EXIT_SUCCESS);
}
