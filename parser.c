#include "parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Instruction *parse_data_instruction(const char *line, HashMap *memory_locations, int *adresse_courante){
    /*Analyse et stocke une ligne de la section .DATA d'un programme en pseudo-assembleur */
    if (line == NULL){
        return NULL;
    }

    //Lecture de la ligne
    char mnemonic[256];
    char operand1[256];
    char operand2[256] = "";  //Initialisation car operand2 est optionnel donc il peut ne rien stocker
    sscanf(line, "%s %s %s", mnemonic, operand1, operand2);  //on récupère chaque élément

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
    On a donc 2 solutions : prendre en argument l'adresse courante mais cette solution n'est pas possible dans notre cas car la signature de la fonction nous ait donné donc elle n'est pas modifiable
    La 2e solution est celle qu'on va implémenter : à chaque création d'une nouvelle instruction, on va stocker l'adresse courante dans le tableau memory_locations dont la clé est "add_seq" et donc on aura accès à l'adresse séquentielle dans laquelle stocker notre variable*/
    
    hashmap_insert(memory_locations, nv_instruction->mnemonic, adresse_courante);   //on insère la variable avec son adresse séquentielle dans le tableau memory_locations

    *adresse_courante += cmp_elt;

    return nv_instruction;
}

// Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count);

// ParserResult *parse(const char *filename);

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

void free_parser_result(ParserResult *result){
    if (result == NULL){
        return;
    }
    if (result->code_instructions != NULL) {
        for (int i = 0; i < result->code_count; i++){
            if (result->code_instructions[i] != NULL){
                free_instruction(result->code_instructions[i]);
            }
        }
        free(result->code_instructions);
    }

    if (result->data_instructions != NULL) {
        for (int i = 0; i < result->data_count; i++){
            if (result->data_instructions[i] != NULL){
                free_instruction(result->data_instructions[i]);
            }
        }
        free(result->data_instructions);
    }
    if (result->labels != NULL) hashmap_destroy(result->labels);
    if (result->memory_locations != NULL) free(result->memory_locations);
    free(result);
}