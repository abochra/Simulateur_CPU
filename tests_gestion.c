#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gestion.h"

int main() {
    MemoryHandler *nv_mem = memory_init(1024); //Initialisation du gestionnaire de memoire
    if (nv_mem == NULL){
        printf("Echec de l'initialisation du gestionnaire de memoire\n");
        return 1;
    }
   
    if (create_segment(nv_mem, "seg1", 200, 100)){ //Creation d'un segment
        printf("Segment seg1 cree\n");
    }else{
        printf("Echec de la creation du segment seg1\n");
    }

    if (remove_segment(nv_mem, "seg1")){  //Suppression d'un segment
        printf("Segment seg1 supprime\n");
    }else{
        printf("Echec de la suppression du segment seg1\n");
    }

    //Liberation de la memoire
    if (nv_mem->allocated != NULL){
        hashmap_destroy(nv_mem->allocated);
    }
    Segment *list_a_liberer = nv_mem->free_list;
    while (list_a_liberer){
        Segment *tmp = list_a_liberer->next;
        free(list_a_liberer);
        list_a_liberer = tmp;
    }
    free(nv_mem->memory);
    free(nv_mem);
    return 0;
}
