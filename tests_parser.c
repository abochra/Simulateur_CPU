#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

#define TOMBSTONE (( void *) - 1)

void afficher_instructions(ParserResult *pr) {
    /* affiche les instructions de pr */

    printf("Instructions .DATA\n");

    for (int i = 0; i < pr->data_count; i++) {
        Instruction *instr = pr->data_instructions[i];
        printf("Instruction %d: %s %s", i+1, instr->mnemonic, instr->operand1);
        if (instr->operand2) {
            printf(", %s", instr->operand2);
        }
        printf("\n");
    }

    printf("\nInstructions .CODE\n");

    for (int i = 0; i < pr->code_count; i++) {
        Instruction *instr = pr->code_instructions[i];
        printf("Instruction %d: %s %s", i+1, instr->mnemonic, instr->operand1);
        if (instr->operand2) {
            printf(", %s", instr->operand2);
        }
        printf("\n");
    }
}

void afficher_labels(ParserResult *pr) {
    /* affiche les etiquettes de pr */
    printf("\nLabels\n");
    for (int i = 0; i < pr->labels->size; i++) {
        // Si entrée est valide (clé non NULL et non tombstone)
        if (pr->labels->table[i].key != NULL && pr->labels->table[i].key != TOMBSTONE) {
            char *label = pr->labels->table[i].key; // Récupère la clé (le label)
            int code_ligne = (int)(long)pr->labels->table[i].value; // Récupère la ligne associée au label
            printf("Label: %s -> Ligne: %d\n", label, code_ligne);
        }
    }
}

int main(){
    /*HashMap *memory_locations = hashmap_create();
    int adresse_courante = 0;
    Instruction *instr1 = parse_data_instruction("X DW 3", memory_locations, &adresse_courante);
    Instruction *instr2 = parse_data_instruction("y DB 4", memory_locations, &adresse_courante);
    Instruction *instr3 = parse_data_instruction("arr DB 5,6,7,8", memory_locations, &adresse_courante);
    Instruction *instr4 = parse_data_instruction("z DB 9", memory_locations, &adresse_courante);
    
    printf("\n--- Contenu de memory_locations ---\n");
    for (int i = 0; i < memory_locations->size; i++) {
        if ((memory_locations->table[i]).key != NULL) {  // Si une clé est présente
            int value = (int )(long)((memory_locations->table[i]).value);
            printf("%s -> %d\n", (memory_locations->table[i]).key, value);
        }
    }

    ParserResult *new_parse = parse ("parser_exemple.txt");
    free_parser_result(new_parse);
    
    free_instruction(instr1);
    free_instruction(instr2);
    free_instruction(instr3);
    free_instruction(instr4);
    hashmap_destroy(memory_locations);*/
    ParserResult* pr = parse("parser_exemple.txt"); 
    afficher_instructions(pr);
    afficher_labels(pr);

    //free_parser_result(pr); 
    return 0;
}