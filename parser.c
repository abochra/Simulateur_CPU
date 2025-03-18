#include "parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Instruction *parse_data_instruction(const char *ligne, HashMap *memory_locations, int *adresse_courante){
    /*Analyse et stocke une ligne de la section .DATA d'un programme en pseudo-assembleur */
    if (ligne == NULL){
        return NULL;
    }

    //Lecture de la ligne
    char mnemonic[256];
    char operand1[256];
    char operand2[256] = "";  //Initialisation car operand2 est optionnel donc il peut ne rien stocker
    sscanf(ligne, "%s %s %s", mnemonic, operand1, operand2);  //on récupère chaque élément

    //Allocation de la mémoire pour la nouvelle instruction
    Instruction *nv_instruction = (Instruction *)malloc(sizeof(Instruction));
    nv_instruction->mnemonic = strdup(mnemonic);
    nv_instruction->operand1 = strdup(operand1);
    if (strcmp(operand2, "") != 0){ //car operand2 est optionnel dans l'instruction (voir sujet)
        nv_instruction->operand2 = strdup(operand2);
    }else{
        nv_instruction->operand2 = NULL;
    }

    //Comptage du nombre d'éléments associés à une adresse
    int cmp_elt = 1;
    char *c = operand2;
    while (*c != '\0'){
        if (*c == ','){
            cmp_elt++;
        }
        c++;
    }
    //Association de la variable mnemonic à son adresse séquentielle dans le dictionnaire memory_locations

    /*Un problème se pose à nous : comment savoir à quelle adresse on doit stocker notre variable ? 
    Nous n'avons pas accès aux éléments de la variable précédente donc on doit trouver une solution pour savoir quelle est l'adresse courante
    On a donc 2 solutions : prendre en argument l'adresse courante ou à chaque création d'une nouvelle instruction, on va stocker l'adresse courante dans le tableau memory_locations et donc on aura accès à l'adresse séquentielle dans laquelle stocker notre variable
    On va implémenter la 1ere solution*/
    
    hashmap_insert(memory_locations, nv_instruction->mnemonic, (void *)(long)*adresse_courante);   //on insère la variable avec son adresse séquentielle dans le tableau memory_locations

    *adresse_courante += cmp_elt;   //on met à jour l'adresse_courante 

    return nv_instruction;
}

Instruction *parse_code_instruction(const char *ligne, HashMap *labels, int code_count) {
    /*Analyse et stocke une ligne de la section .CODE.*/
    if (ligne == NULL) return NULL; 
    char l[256], m2[256], m3[256], m4[256];
    int nb = sscanf(ligne, "%s %s %s %s", l, m2, m3, m4);
    char* mnemonic = NULL;
    char* operand1 = NULL;
    char* operand2 = NULL; // facultative 

    // verifier si l est bien une etiquette (:)
    if (nb >= 2 && l[strlen(l) - 1] == ':') { // si il y au moins deux elements et que la premier contient ':' OK
        l[strlen(l) - 1] = '\0'; // on enleve ':'
        int ins = hashmap_insert(labels, l, (void *)code_count); // on ajoute cette etiquette a labels
        if (ins == 0) printf("non inserée, table pleine\n");
        mnemonic = strdup(m2);
        if (nb >= 3) operand1 = strdup(m3);
        if (nb >= 4) operand2 = strdup(m4);
    }
    else { // pas d'etiquette l est un mnemonique 
        mnemonic = strdup(l);
        if (nb >= 2) operand1 = strdup(m2);
        if (nb >= 3) operand2 = strdup(m3);
    }

    // la nouvelle instruction
    Instruction *instr = (Instruction *)malloc(sizeof(Instruction));
    if (!instr) return NULL;
    instr->mnemonic = mnemonic;   
    instr->operand1 = operand1;
    instr->operand2 = operand2;

    return instr;
}


ParserResult *parse(const char *filename) {
    /*Analyse un fichier assembleur complet en identifiant les sections .DATA et .CODE, 
    en traitant chaque ligne, construit une structure complète ParserResult qui contient tous les
    éléments extraits du fichier
    on passe deux fois sur le fichier
*/
    // 1er passage dans le fichier
    FILE* f = fopen(filename, "r"); 
    if (!f) {
        printf("erreur d'ouverture du fichier\n"); 
        return NULL; 
    }

    char ligne[256]; // lecture de la ligne 
    int d, c; // data et code dans la ligne
    int  d_nb = 0, c_nb = 0; // nb de data et code en tout

    // parcourt de chaque ligne pour compter le nb de c et d (pour allouer)
    while (fgets(ligne, sizeof(ligne), f)) {
        d = 0; c = 0; 
        if (strncmp(ligne, ".DATA", 5) == 0) {
            d = 1;
        }
        else if (strncmp(ligne, ".CODE", 5) == 0) {
            c = 1; 
        }
        if (d != 0 && strlen(ligne) > 1) d_nb++; 
        if (c != 0 && strlen(ligne) > 1) c_nb++; 
    }

    fclose(f); 

    // allocations 
    ParserResult* PR = (ParserResult *)malloc(sizeof(ParserResult));
    PR->data_instructions = malloc(d_nb * sizeof(Instruction *));
    PR->code_instructions = malloc(c_nb * sizeof(Instruction *));

    PR->data_count = 0; PR->code_count = 0;
    PR->labels = hashmap_create(100); // ?? 100
    PR->memory_locations = hashmap_create(100);

    // 2e passage dans le fichier
    FILE* f = fopen(filename, "r"); 
    if (!f) {
        printf("erreur d'ouverture du fichier\n"); 
        free(PR); 
        return NULL; 
    }

    int ad_cour = 0; // addresse courante 
    int code_ligne_cour = 0; // on est au debut

    while (fgets(ligne, sizeof(ligne), f)) {
        d = 0; c = 0; 
        if (strncmp(ligne, ".DATA", 5) == 0) {
            d = 1;
        }
        if (strncmp(ligne, ".CODE", 5) == 0) {
            c = 1;
        }
        if (d != 0 && strlen(ligne) > 1) {
            Instruction *instr = parse_data_instruction(ligne, PR->memory_locations, &ad_cour);
            PR->data_instructions[PR->data_count++] = instr;
        }
        if (c != 0 && strlen(ligne) > 1) {
            Instruction *instr = parse_code_instruction(ligne, PR->labels, &code_ligne_cour);
            PR->code_instructions[PR->code_count++] = instr;
            code_ligne_cour++;
        }
    }
    fclose(f); 

    return PR; 
}

void free_instruction(Instruction *instr){  //Fonction auxiliaire ajoutée
    if (instr) {
        free(instr->mnemonic);
        free(instr->operand1);
        if (instr->operand2) {
            free(instr->operand2);
        }
        free(instr);
    }
}

void free_parser_PR(ParserResult *PR){
    if (PR == NULL){
        return;
    }
    if (PR->code_instructions != NULL) {
        for (int i = 0; i < PR->code_count; i++){
            if (PR->code_instructions[i] != NULL){
                free_instruction(PR->code_instructions[i]);
            }
        }
        free(PR->code_instructions);
    }

    if (PR->data_instructions != NULL) {
        for (int i = 0; i < PR->data_count; i++){
            if (PR->data_instructions[i] != NULL){
                free_instruction(PR->data_instructions[i]);
            }
        }
        free(PR->data_instructions);
    }
    if (PR->labels != NULL) hashmap_destroy(PR->labels);
    if (PR->memory_locations != NULL) free(PR->memory_locations);
    free(PR);
}