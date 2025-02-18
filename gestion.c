#include <stdlib.h>
#include <stdio.h>

#include "gestion.h"

MemoryHandler *memory_init(int size) {
    /* initialise le gestionnaire de memoire */
    MemoryHandler* memo = (MemoryHandler*)malloc(sizeof(MemoryHandler));
    if (memo == NULL) {
        printf("Erreur alloc"); return NULL;
    }
    Segment* seg = (Segment*)malloc(sizeof(Segment));
    if (seg == NULL) {
        printf("Erreur alloc"); free(memo); return NULL;
    }
    seg->start = 0; 
    seg->size = size;
    seg->next = NULL;
    // Initialiser le gestionnaire de mémoire
    memo->memory = NULL; 
    memo->total_size = size;
    memo->free_list = seg;
    memo->allocated = hashmap_create();
    return memo;
}
