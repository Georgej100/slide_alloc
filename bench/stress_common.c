

/*
Code from:
https://github.com/node-dot-cpp/alloc-test/blob/master/src/allocator_tester.h#L166
-------------------------------------------------------------------------------
 * Copyright (c) 2018, OLogN Technologies AG
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the <organization> nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * -------------------------------------------------------------------------------
 * 
 * Memory allocator tester
 * 
 * v.1.00    Jun-22-2018    Initial release
 * 
 * -------------------------------------------------------------------------------

*/

#include "../bench/stress_common.h"
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stddef.h>

double Pareto_80_20_6[7] = {
	0.262144000000,
	0.393216000000,
	0.245760000000,
	0.081920000000,
	0.015360000000,
	0.001536000000,
	0.000064000000};

void Pareto_80_20_6_Init( Pareto_80_20_6_Data* arg_data, uint32_t itemCount )
{
    arg_data->probabilityRanges[0] = (uint32_t)(UINT32_MAX * Pareto_80_20_6[0]);
    arg_data->probabilityRanges[5] = (uint32_t)(UINT32_MAX * (1. - Pareto_80_20_6[6]));
    for ( size_t i=1; i<5; ++i )
        arg_data->probabilityRanges[i] = arg_data->probabilityRanges[i-1] + (uint32_t)(UINT32_MAX * Pareto_80_20_6[i]);
    arg_data->offsets[0] = 0;
    arg_data->offsets[7] = itemCount;
    for ( size_t i=0; i<6; ++i )
        arg_data->offsets[i+1] = arg_data->offsets[i] + (uint32_t)(itemCount * Pareto_80_20_6[6-i]);
}

size_t Pareto_80_20_6_Rand( Pareto_80_20_6_Data* arg_data, uint32_t rnum1, uint32_t rnum2 )
{
	Pareto_80_20_6_Data data = *arg_data;
	
	size_t idx = 6;
	if ( rnum1 < data.probabilityRanges[0] )
		idx = 0;
	else if ( rnum1 < data.probabilityRanges[1] )
		idx = 1;
	else if ( rnum1 < data.probabilityRanges[2] )
		idx = 2;
	else if ( rnum1 < data.probabilityRanges[3] )
		idx = 3;
	else if ( rnum1 < data.probabilityRanges[4] )
		idx = 4;
	else if ( rnum1 < data.probabilityRanges[5] )
		idx = 5;
	
	uint32_t rangeSize = data.offsets[ idx + 1 ] - data.offsets[ idx ];
	uint32_t offsetInRange = (rangeSize > 0) ? (rnum2 % rangeSize) : 0;
	return data.offsets[ idx ] + offsetInRange;
}

size_t rand_inv_size(size_t max_size) {
    if (max_size <= 1) return 1;

    // 1. Pick a power-of-2 bucket [2^k, 2^(k+1)] with equal probability
    // (Since integral of 1/x from 2^k to 2^(k+1) is always ln(2))
    int num_buckets = (int)log2((double)max_size);
    if (num_buckets < 1) num_buckets = 1;

    int bucket = rand() % num_buckets;
    double a = (double)(1ULL << bucket);
    double b = a * 2.0;
    if (b > (double)max_size) b = (double)max_size;

    // 2. Sample along the linear PDF segment from 1/a to 1/b
    double u = (double)rand() / ((double)RAND_MAX + 1.0);
    double r = a / b;
    double t = (sqrt(1.0 + u * (r * r - 1.0)) - 1.0) / (r - 1.0);

    return (size_t)(a + t * (b - a));
}

size_t get_current_rss()
{
	FILE *f = fopen("/proc/self/statm", "r");
	size_t rss_kib = 0;

	if (f) 
	{
    	long pages_resident;
    	long pages_total;

    	if (fscanf(f, "%ld %ld", &pages_total, &pages_resident) == 2) 
		{
        	rss_kib =
            (size_t)pages_resident *
            (size_t)sysconf(_SC_PAGESIZE) / 1024;
    	}

    	fclose(f);
		return rss_kib;
	}
	return 0;
}


