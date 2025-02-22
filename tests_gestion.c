#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gestion.h"

int main() {
    MemoryHandler *nv_mem = memory_init(1024);
    //fonction en cours d'écriture...
    free(nv_mem);
    return 0;
}
