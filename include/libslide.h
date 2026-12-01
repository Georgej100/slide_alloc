#pragma once
#include <stdint.h>


typedef int32_t table_id_t;


int heap_init(size_t initial_size, size_t num_entries);

table_id_t salloc(size_t size);

int sfree(table_id_t id);

void* dereference(table_id_t id);

int exit_dereference(table_id_t id);

int bubble_compact();

void print_heap();

void print_master_table();