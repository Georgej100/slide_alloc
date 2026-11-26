#pragma once
#include <stdint.h>

void* get_memory(size_t size);

int release_memory(void* start, size_t size);