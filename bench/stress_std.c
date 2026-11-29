#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdatomic.h>
#include <sys/resource.h>
#include <malloc.h>
#include "../bench/test_params.h"
#include "../bench/stress_common.h"

_Atomic size_t total_needed = 0;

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
    size_t sizes[(NUM_SLOTS / NUM_THREADS)];
    for (size_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++) 
    {
        slots[i] = NULL;
    }

    while (1)
    {
        //uint64_t r64 = next_u64();
        //size_t slot = Pareto_80_20_6_Rand(&pareto_data, (uint32_t)(r64 & 0xFFFFFFFF), (uint32_t)(r64 >> 32));
        size_t slot = rand() % (NUM_SLOTS / NUM_THREADS);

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

    pthread_t thread[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_create(&thread[i], NULL, stress_func, NULL);
    }

    while(1)
    {
        delay(1);
        printf("%ld", atomic_load(&total_needed) / 1024);

        struct rusage usage;
        getrusage(RUSAGE_SELF, &usage);
        printf(", %ld ", usage.ru_maxrss);

        

        struct mallinfo2 mi = mallinfo2();
        // mi.arena    = total non-mmapped bytes allocated from OS
        // mi.uordblks = total allocated space (in use)
        // mi.fordblks = total free space (fragmented holes)

        double heap_frag_pct = ((double)mi.fordblks / mi.arena) * 100.0;

        fprintf(file, "%ld, %ld, %lf\n", atomic_load(&total_needed) / 1024, usage.ru_maxrss, heap_frag_pct);
        fflush(file); // Force write to disk immediately
    }
    

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(thread[i], NULL);
    }



    return 0;
}