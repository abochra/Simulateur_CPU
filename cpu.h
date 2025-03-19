#ifndef CPU_H
#define CPU_H

#include <stdlib.h>
#include <stdio.h>
#include "hash.h"
#include "gestion.h"

typedef struct{
    MemoryHandler* memory_handler;
    Hashmap *context;
}


#endif
