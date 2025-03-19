#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "cpu.h"

CPU *cpu_init(int memory_size){
    CPU *new_cpu = (CPU *)malloc(sizeof(CPU));
    new_cpu->memory_handler = memory_init(memory_size);
    new_cpu->context = hashmap_create();
    hashmap_insert(new_cpu->context, "AX", 0);
    hashmap_insert(new_cpu->context, "BX", 0);
    hashmap_insert(new_cpu->context, "CX", 0);
    hashmap_insert(new_cpu->context, "DX", 0);

    return new_cpu;
}

void cpu_destroy(CPU *cpu){
    //Liberation de memory_handler a venir
    hashmap_destroy(cpu->context);
    free(cpu);
}

void* store(MemoryHandler *handler, const char *segment_name, int pos, void *data);

void* load(MemoryHandler *handler, const char *segment_name, int pos);

void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count);

void print_data_segment(CPU *cpu);