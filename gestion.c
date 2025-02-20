#include <stdlib.h>
#include <stdio.h>

#include "gestion.h"

MemoryHandler *memory_init(int size) {
    /* initialise le gestionnaire de memoire avec une taille size */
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
    // Initialiser le gestionnaire de memoire
    memo->memory = NULL; 
    memo->total_size = size;
    memo->free_list = seg;
    memo->allocated = hashmap_create();
    return memo;
}

Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev) {
    /*  retourne un tel segment ayant le start et le size indique en param, qui est libre 
        s'il il existe sinon retourne NULL
            prev : permet de recupere un pointeur sur le segment libre qui le precede dans free_list
    */
    if (handler == NULL) return NULL; // err : si handler est null
    Segment* cour = handler->free_list; // segment courant dans le handler
    *prev = NULL; // au debut pointe sur rien 
    
    while (cour != NULL) {
        int end = cour->start + cour->size; 
        if (cour->start <= start && end >= start + size) {
            return cour; // segment trouve pouvant contenir le segment a allouer 
        *prev = cour; // maj du pointeur prec 
        cour = cour->next;
    }

    return NULL; // aucun trouve 
}