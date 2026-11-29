#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <malloc.h>
#include "../bench/test_params.h"
#include "../bench/stress_common.h"


static uint64_t rng_state = RNG_SEED;
static inline uint64_t next_u64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void delay(int number_of_seconds)
{
    // Storing start time
    clock_t start_time = clock();

    // Looping till required time is not achieved
    while (clock() - start_time < number_of_seconds * CLOCKS_PER_SEC)
        ;
}

void* stress_func(void* arg)
{
    arg = arg;
    Pareto_80_20_6_Data pareto_data;
    Pareto_80_20_6_Init(&pareto_data, (NUM_SLOTS / NUM_THREADS));

    void* slots[(NUM_SLOTS / NUM_THREADS)];
    for (size_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++) 
    {
        slots[i] = NULL;
    }

    while (1)
    {
        uint64_t r64 = next_u64();
        size_t slot = Pareto_80_20_6_Rand(&pareto_data, (uint32_t)(r64 & 0xFFFFFFFF), (uint32_t)(r64 >> 32));

        if(slots[slot] == NULL)
        {
            void* token = malloc((rand() % (MAX_ALLOC_SIZE - MIN_ALLOC_SIZE + 1)) + MIN_ALLOC_SIZE);
            if(token == NULL)
            {
                perror("ALLOCATOR CRASH!!\n");
            }
            slots[slot] = token;
        }
        else
        {
            slots[slot] = NULL;
            free(slots[slot]);
        }
        
    }
    

    return NULL;
}

int main()
{
    srand(RNG_SEED);

    pthread_t thread[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_create(&thread[i], NULL, stress_func, NULL);
    }

    while (1)
    {
        delay(3);
        malloc_stats();
    }
    

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(thread[i], NULL);
    }



    return 0;
}

