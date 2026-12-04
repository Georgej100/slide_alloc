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
#include "libslide.h"


_Atomic size_t total_needed = 0;

FILE* file;


static inline uint64_t next_u64(uint64_t* rng_state) {
    uint64_t z = (*rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}


static size_t pick_size(long iter, uint64_t* rng_state)
{
    // phase changes every 20k iterations
    int phase = (iter / 20000) % 4;
    static const size_t lo[] = {16,   256,  4096, 64};
    static const size_t hi[] = {128, 2048, 32768, 512};
    return lo[phase] + (size_t)(next_u64(rng_state) % (hi[phase] - lo[phase]));
}

void* stress_func(void* arg)
{
    arg = arg;
    uint64_t rng_state = RNG_SEED;
    Pareto_80_20_6_Data pareto_data;
    Pareto_80_20_6_Init(&pareto_data, (NUM_SLOTS / NUM_THREADS));

    table_id_t slots[(NUM_SLOTS / NUM_THREADS)];
    size_t sizes[(NUM_SLOTS / NUM_THREADS)];
    
    for (table_id_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++)
    {
        slots[i] = -1;
        sizes[i] = 0;
    }
    

    for(int time = 0; time < TEST_DURATION; time++)
    {
        uint64_t r64 = next_u64(&rng_state);
        table_id_t slot = Pareto_80_20_6_Rand(&pareto_data, (uint32_t)(r64 & 0xFFFFFFFF), (uint32_t)(r64 >> 32));

        if(slots[slot] == -1)
        {
            size_t size = pick_size(time, &rng_state);
            table_id_t token = salloc(size);
            if(token < 0)
            {
                printf("%d\n", token);
                perror("ALLOCATOR CRASH!!\n");
                abort();
            }
            atomic_fetch_add(&total_needed, size);
            slots[slot] = token;
            sizes[slot] = size;
            *(size_t*)dereference(token) = size;
            exit_dereference(token);
        }
        else
        {
            if(*(size_t*)dereference(slots[slot]) != sizes[slot])
            {
                perror("HEAP CORRUPTION!!\n");
                abort();
            }
            exit_dereference(slots[slot]);
            sfree(slots[slot]);
            atomic_fetch_sub(&total_needed, sizes[slot]);
            slots[slot] = -1;
            
        }
        if(time % 10 == 0)
        {
            fprintf(file, "%ld, %ld\n", total_needed / 1024, get_current_rss());
            
        }
        if(time % 101 == 0)
        {
            //bubble_compact();
        }
        if (time % 50000 == 0) {
            for (size_t i = 0; i < (NUM_SLOTS / NUM_THREADS); i++) {
            if (slots[i] != -1 && (next_u64(&rng_state) % 10) < 7) {
                sfree(slots[i]);
                atomic_fetch_sub(&total_needed, sizes[i]);
                slots[i] = -1;
            }
        }
}
    }
    fflush(file);

    return NULL;
}


int main(int argc, char const *argv[])
{
    heap_init(50000 * 4096, NUM_SLOTS + 10);
    srand(RNG_SEED);
    (void)argc;
    file = fopen(argv[1], "a");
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

    

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(thread[i], NULL);

}
