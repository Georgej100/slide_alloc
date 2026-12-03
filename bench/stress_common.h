#pragma once
#include <stdint.h>
#include <stddef.h>

typedef struct 
{
	uint32_t probabilityRanges[6];
	uint32_t offsets[8];
} Pareto_80_20_6_Data;

void Pareto_80_20_6_Init( Pareto_80_20_6_Data* arg_data, uint32_t itemCount );
size_t Pareto_80_20_6_Rand( Pareto_80_20_6_Data* arg_data, uint32_t rnum1, uint32_t rnum2 );

size_t rand_inv_size(size_t max_size);

size_t get_current_rss();
