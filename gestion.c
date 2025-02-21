#include <stdlib.h>
#include <stdio.h>

#include "gestion.h"

MemoryHandler *memory_init(int size) {
    /* Initialise le gestionnaire de memoire avec une taille size */
    MemoryHandler* memo = (MemoryHandler*)malloc(sizeof(MemoryHandler));
    if (memo == NULL) {
        printf("Erreur allocation"); 
        return NULL;
    }
    Segment* seg = (Segment*)malloc(sizeof(Segment));
    if (seg == NULL) {
        printf("Erreur allocation"); 
        free(memo); 
        return NULL;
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
    /*  Retourne un tel segment ayant le start et le size indique en parametre, qui est libre 
        s'il existe sinon retourne NULL
            prev : permet de recuperer un pointeur sur le segment libre qui le precede dans free_list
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
}

int create_segment(MemoryHandler *handler, const char *name, int start, int size){
    /*Alloue dynamiquement un segment de memoire de taille size a l'adresse memoire start
    */
    if (handler == NULL || name == NULL) return 0; //Si le handler est vide ou name est NULL, on a une erreur
    
    Segment *prev = NULL;
    Segment *segfree = find_free_segment(handler, start, size, &prev);  //Verifie qu'un espace memoire libre suffisant est disponible

    if (segfree != NULL){  //Si c'est le cas, on cree un nouveau segment new_seg
        Segment *new_seg = (Segment *)malloc(sizeof(Segment));
        new_seg->size = size;
        new_seg->start = start;
        new_seg->next = NULL;
    }else{ //Sinon, on retourne 0
        return 0;
    }

    int ajout_allocated = hashmap_insert(handler->allocated, name, segfree);  //On ajoute le nouveau segment cree dans la table de hachage allocated du handler
    if (ajout_allocated == 0){ //Si l'ajout echoue
        free(new_seg);
        return 0;
    }

    int fin = start + size; //indice pour le remplacement du deuxieme segment libre dans free_list

    if (segfree->start == start){ //Si on a alloue de la memoire pour notre segment qu'on ajoute des le debut d'un espace libre disponible dans free_list alors il faut decaler le debut de notre espace memoire libre
        segfree->start = fin; //notre nouvel emplacement libre commence a la fin de celui qu'on vient d'allouer
        segfree->size -= size;  //on enleve la taille du segment qu'on vient d'allouer dans le reste d'espace memoire disponible
        if (segfree->size == 0){ //Si on a plus d'espace memoire disponible, on le libere
            if (prec){ 
                prec->next = segfree->next;
            }else{ 
                handler->free_list = segfree->next;
            }
            free(segfree);
        }
    }else{ //Sinon, on cree deux segments libres, un avant et un apres le segment pris
        Segment *nouveau_avant = (Segment *)malloc(sizeof(Segment));
        nouveau_avant->start = segfree->start; //on commence ou l'espace memoire disponible commencait
        nouveau_avant->size = start - segfree->start; //sa taille correspond a l'espace qui est entre le debut de l'espace memoire dispo et le debut du nouveau segment insere
        nouveau_avant->next = NULL; //rien ne suit puisque la suite a ete alloue par le nouveau segment insere

        Segment *nouveau_apres = (Segment *)malloc(sizeof(Segment));
        nouveau_apres->start = fin;   //On cree le deuxieme segment libre qui va commencer a la fin de celui qu'on insere
        nouveau_apres->size = (segfree->start + segfree->size) - fin; //Sa taille sera la taille initial de segfree moins la taille du segment insere 
        nouveau_apres->next = segfree->next;

        //On place ces deux segments libres dans la liste free_list
        if (prec){
            prec->next = nouveau_avant;
        }else{
            handler->free_list = nouveau_avant;
        }
        nouveau_avant->next = nouveau_apres;

        free(segfree);
    }

    return 1;
}

int remove_segment(MemoryHandler *handler, const char *name){
    /*Libere un segment de memoire alloue et ajout dans la liste des segments libres
    */
    if (handler == NULL || name == NULL) return -1; //Si le handler est vide ou name est NULL, on a une erreur
    
    Segment *seg_a_liberer = (Segment *)hashmap_get(handler->allocated, name); //On recupere d'abord le segment dans la table de hachage allocated pour voir s'il existe et le reutiliser lorsqu'on l'ajoutera dans la liste free_list

    if (seg_a_liberer == NULL) return 0; //Si le segment a liberer n'existe pas

    hashmap_remove(handler->allocated, name); //On le supprime de la table de hachage allocated

    //Ajout dans la liste des segments libres free_list
    Segment *prec = NULL;
    Segment *courant = handler->free_list;

    while (courant != NULL && courant->start < seg_a_liberer->start){ //On parcourt la liste free_list pour trouver la position de notre segment a placer
        prec = courant;
        courant = courant->next;
    }
    //Lorsqu'on sort de la boucle, on a trouve l'emplacement ou mettre notre segment
    seg_a_liberer->next = courant; //Le segment courant a un start inferieur au segment qu'on ajoute dans la liste donc il le suit
    if (prec == NULL){  //Segment a placer en premiere position
        handler->free_list = seg_a_liberer;
    }else{
        prec->next = seg_a_liberer;
    }

    //Si on a un espace libre avant l'espace du segment libere
    if (prec != NULL && (prec->start + prec->size) == seg_a_liberer->start){
        prec->size += seg_a_liberer->size; //on ajoute a la taille de l'espace precedant le segment a liberer la taille de celui-ci puisque il va etre retirer
        prec->next = seg_a_liberer->next;  
        free(seg_a_liberer);               //on libere l'espace utilise par le segment qu'on doit libere
        seg_a_liberer = prec;              
    }

    //Si on a un espace libre apres l'espace du segment libere
    if (courant != NULL && (seg_a_liberer->start + seg_a_liberer->size) == courant->start){
        seg_a_liberer->size += courant->size;  //on ajoute a la taille de l'espace a liberer la taille de l'espace qui le suit
        seg_a_liberer->next = courant->next;   
        free(courant);                         //on libere l'espace libre individuel courant puisqu'on l'a ajoute au segment a liberer
    }

    return 1;
}