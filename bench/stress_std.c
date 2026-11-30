#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdatomic.h>
#include <sys/resource.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>
#include "../bench/test_params.h"
#include "../bench/stress_common.h"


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

    void* slots[(NUM_SLOTS / NUM_THREADS)];
    size_t sizes[(NUM_SLOTS / NUM_THREADS)];
    for (size_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++) 
    {
        if (i % 3 == 0)
        {
            size_t size = rand_inv_size(MAX_ALLOC_SIZE) + MIN_ALLOC_SIZE;
            void* token = malloc(size);
            if(token == NULL)
            {
                perror("ALLOCATOR CRASH!!\n");
            }
            slots[i] = token;
            sizes[i] = size;
            atomic_fetch_add(&total_needed, size);
            *(size_t*)token = size;
        }
        else
        {
            slots[i] = NULL;
        }
        
        
        
    }
    atomic_fetch_add(&align, 1);

    while (1)
    {
        uint64_t r64 = next_u64();
        size_t slot = Pareto_80_20_6_Rand(&pareto_data, (uint32_t)(r64 & 0xFFFFFFFF), (uint32_t)(r64 >> 32));

        if(slots[slot] == NULL)
        {
            size_t size = rand_inv_size(MAX_ALLOC_SIZE) + MIN_ALLOC_SIZE;
            void* token = malloc(size);
            if(token == NULL)
            {
                perror("ALLOCATOR CRASH!!\n");
            }
            slots[slot] = token;
            sizes[slot] = size;
            atomic_fetch_add(&total_needed, size);
            *(size_t*)token = size;
        }
        else
        {
            if(*(size_t*)slots[slot] != sizes[slot])
            {
                perror("HEAP CORRUPTION!!\n");
            }
            
            free(slots[slot]);
            slots[slot] = NULL;
            atomic_fetch_sub(&total_needed, sizes[slot]);
        }
        
    }
    

    return NULL;
}


int main(int argc, char const *argv[])
{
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

    while (align != NUM_THREADS)
    {
        continue;
    }
    

    for(int x = 0; x < TEST_DURATION; x++)
    {
        sleep(1);
        fprintf(file, "%ld, %ld\n", total_needed / 1024, get_current_rss());
        fflush(file);
    }

    exit(EXIT_SUCCESS);
}
