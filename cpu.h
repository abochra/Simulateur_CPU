#ifndef CPU_H
#define CPU_H

#include <stdlib.h>
#include <stdio.h>
#include "hash.h"
#include "gestion.h"
#include "parser.h"

typedef struct{
    MemoryHandler* memory_handler;  // Gestionnaire de mémoire
    HashMap *context;               // Registres (AX, BX, CX, DX)
    HashMap *constant_pool;         // Table de hachage pour stocker les valeurs immédiates
}CPU;

CPU *cpu_init(int memory_size);

void cpu_destroy(CPU *cpu);

void* store(MemoryHandler *handler, const char *segment_name, int pos, void *data);

void* load(MemoryHandler *handler, const char *segment_name, int pos);

void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count);

void print_data_segment(CPU *cpu);

int matches(const char *pattern, const char *string);

void *immediate_adressing(CPU *cpu, const char *operand);



#endif
