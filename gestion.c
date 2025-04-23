#include <stdlib.h>
#include <stdio.h>

#include "gestion.h"
#include "hash.h"

MemoryHandler *memory_init(int size) {
    /* Initialise le gestionnaire de memoire avec une taille size 
    */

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

    // Initialiser le tableau de pointeurs memory
    memo->memory = (void **)malloc(size*sizeof(void *)); 
    for (int j=0; j < size; j++){
        memo->memory[j] = NULL;
    }
    memo->total_size = size;
    memo->free_list = seg;

    // Création de la table de hachage des segments alloués
    memo->allocated = hashmap_create();

    return memo;
}

Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev) {
    /*  Retourne un tel segment ayant le start et le size indiqué en parametre, qui est libre s'il existe sinon retourne NULL
    prev : permet de recuperer un pointeur sur le segment libre qui le precede dans free_list
    */

    // Vérification des arguments de la fonction
    if (handler == NULL) return NULL;

    Segment* cour = handler->free_list; // Segment courant dans le handler
    *prev = NULL; // Au debut, pointe sur rien 
    
    while (cour != NULL) {  // Parcours des segments libres
        int end = cour->start + cour->size; 
        if (cour->start <= start && end >= start + size) {
            return cour; // Segment trouvé pouvant contenir le segment à allouer 
        }
        *prev = cour; // Mise à jour du pointeur prev 
        cour = cour->next;
    }

    return NULL; // Aucun trouvé
}

int create_segment(MemoryHandler *handler, const char *name, int start, int size){
    /* Alloue dynamiquement un segment de mémoire de taille size à l'adresse memoire start
    */

    // Vérification des arguments de la fonction
    if (handler == NULL || name == NULL) return 0;
    
    Segment *prec = NULL;
    Segment *segfree = find_free_segment(handler, start, size, &prec);  // Vérifie qu'un espace mémoire libre suffisant est disponible

    if (segfree == NULL){  // Si ce n'est pas le cas, on retourne 0
        printf("L'espace mémoire de taille %d commençant à %d pour le segment %s n'est pas libre\n", size, start, name);
        return 0;
    }
    Segment *new_seg = (Segment *)malloc(sizeof(Segment)); // Sinon, on crée un nouveau segment
    if (new_seg == NULL){
        printf("Erreur d'allocation du nouveau segment\n");
        return 0;   // Erreur d'allocation
    }
    new_seg->size = size;
    new_seg->start = start;
    new_seg->next = NULL;

    int ajout_allocated = hashmap_insert(handler->allocated, name, new_seg);  // On ajoute le nouveau segment crée dans la table de hachage allocated du handler
    if (ajout_allocated == 0){ // Si l'ajout échoue
        printf("L'ajout du segment %s dans la table de hachage allocated a échoué\n", name);
        free(new_seg);
        return 0;
    }

    int fin = start + size; // Indice pour le remplacement du deuxième segment libre dans free_list

    if (segfree->start == start){ // Si on a alloué de la mémoire pour notre segment qu'on ajoute dès le début d'un espace libre disponible dans free_list alors il faut décaler le début de notre espace mémoire libre
        segfree->start = fin; // Notre nouvel emplacement libre commence à la fin de celui qu'on vient d'allouer
        segfree->size -= size;  // On enlève la taille du segment qu'on vient d'allouer dans le reste d'espace mémoire disponible
        if (segfree->size == 0){ // Si on a plus d'espace mémoire disponible, on le libère
            if (prec){ 
                prec->next = segfree->next;
            }else{ 
                handler->free_list = segfree->next;
            }
            free(segfree);
        }
    }else{ // Sinon, on crée deux segments libres, un avant et un après le segment pris
        Segment *nouveau_avant = (Segment *)malloc(sizeof(Segment));
        if (nouveau_avant == NULL){
            free(new_seg);
            return 0;
        }
        nouveau_avant->start = segfree->start; // On commence où l'espace memoire disponible commençait
        nouveau_avant->size = start - segfree->start; // Sa taille correspond à l'espace qui est entre le debut de l'espace memoire disponible et le début du nouveau segment inséré
        nouveau_avant->next = NULL; // Rien ne suit puisque la suite a été alloué par le nouveau segment inséré

        Segment *nouveau_apres = (Segment *)malloc(sizeof(Segment));
        if (nouveau_apres == NULL){
            free(nouveau_avant);
            free(new_seg);
            return 0;
        }
        nouveau_apres->start = fin;   // On crée le deuxième segment libre qui va commencer à la fin de celui qu'on insere
        nouveau_apres->size = (segfree->start + segfree->size) - fin; // Sa taille sera la taille initiale de segfree moins la taille du segment inséré 
        nouveau_apres->next = segfree->next;

        // On place ces deux segments libres dans la liste free_list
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
    /* Libère un segment de memoire alloué et ajout dans la liste des segments libres
    */

    // Vérification des arguments de la fonction
    if (handler == NULL || name == NULL) return -1;
    
    Segment *seg_a_liberer = (Segment *)hashmap_get(handler->allocated, name); // On récupère d'abord le segment dans la table de hachage allocated pour voir s'il existe et le réutiliser lorsqu'on l'ajoutera dans la liste free_list

    if (seg_a_liberer == NULL) return 0; // Si le segment à libérer n'existe pas

    hashmap_remove(handler->allocated, name); // On le supprime de la table de hachage allocated

    // Ajout dans la liste des segments libres free_list
    Segment *prec = NULL;
    Segment *courant = handler->free_list;

    while (courant != NULL && courant->start < seg_a_liberer->start){ // On parcourt la liste free_list pour trouver la position de notre segment à placer
        prec = courant;
        courant = courant->next;
    }
    // Lorsqu'on sort de la boucle, on a trouvé l'emplacement où mettre notre segment
    seg_a_liberer->next = courant; // Le segment courant a un start inferieur au segment qu'on ajoute dans la liste donc il le suit
    if (prec == NULL){  // Segment à placer en premiere position
        handler->free_list = seg_a_liberer;
    }else{
        prec->next = seg_a_liberer;
    }

    // Si on a un espace libre avant l'espace du segment libéré
    if (prec != NULL && (prec->start + prec->size) == seg_a_liberer->start){
        prec->size += seg_a_liberer->size; // On ajoute à la taille de l'espace précédant le segment à libérer la taille de celui-ci puisque il va être retirer
        prec->next = seg_a_liberer->next;
        free(seg_a_liberer);        // On libère l'espace utilisé par le segment qu'on doit libérer
        seg_a_liberer = prec;              
    }

    // Si on a un espace libre après l'espace du segment libéré
    if (courant != NULL && (seg_a_liberer->start + seg_a_liberer->size) == courant->start){
        seg_a_liberer->size += courant->size;  // On ajoute à la taille de l'espace à libérer la taille de l'espace qui le suit
        seg_a_liberer->next = courant->next;   
        free(courant);                         // On libère l'espace libre individuel courant puisqu'on l'a ajouté au segment à libérer
    }
    return 1;
}

int find_first_free_address(MemoryHandler *handler, int size) {  // Fonction auxiliaire ajouté
    /* Trouve la première adresse libre disponible dans la liste des segments libres
    */

    // Vérification des arguments de la fonction
    if (!handler || size <= 0) return -1;

    Segment *current = handler->free_list;

    while (current) { // Parcours de la liste des segments libres
        if (current->size >= size) {
            return current->start;
        }
        current = current->next;
    }

    // Aucun segment libre suffisant trouvé
    return -1;
}
