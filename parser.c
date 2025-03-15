#include "parser.h"
#include <stdlib.h>
#include <stdio.h>

Instruction *parse_data_instruction(const char *line, HashMap *memory_locations){
    /*Analyse et stocke une ligne de la section .DATA d'un programme en pseudo-assembleur */
    if (line == NULL){
        return NULL;
    }

    //Lecture de la ligne
    char mnemonic[256];
    char operand1[256];
    char operand2[256];
    sscanf(line, "%s %s %s", mnemonic, operand1, operand2);  //on récupère chaque élément

    //Allocation de la mémoire pour la nouvelle instruction
    Instruction *nv_instruction = (Instruction *)malloc(sizeof(Instruction));
    nv_instruction->mnemonic = strdup(mnemonic);
    nv_instruction->operand1 = strdup(operand1);
    if (operand2 != NULL){ //car operand2 est optionnel dans l'instruction (voir sujet)
        nv_instruction->operand2 = strdup(operand2);
    }else{
        nv_instruction->operand2 = NULL;
    }

    //Comptage du nombre d'éléments associés à une adresse
    int cmp_elt = 1;
    char *c = operand2;
    while (*c != NULL){
        if (*c == ','){
            cmp_elt++;
        }
        c++;
    }
    //Association de la variable mnemonic à son adresse séquentielle dans le dictionnaire memory_locations
    // int addresse_sequentielle = adresse_courante;
    // hashmap_insert(memory_locations, mnemonic, &addresse_sequentielle);
    // adresse_courante += cmp_elt;  //l'adresse courante devient 

    return nv_instruction;
}

Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count){

}

ParserResult *parse(const char *filename){

}

void free_parser_result(ParserResult *result){

}